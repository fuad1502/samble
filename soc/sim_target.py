#!/usr/bin/env python3

import argparse
import sys

from migen import *  # pyright: ignore[reportWildcardImportFromLibrary]

from litex.tools import litex_sim

from fractions import Fraction

from ble_phy import BlePhy, BlePhyPad, BlePhyPadDdr
from timer import Timer


class BlePhySimSoC(litex_sim.SimSoC):
    CPU_CLOCK_RATE: float = 50e6

    def __init__(self, **kwargs):
        super().__init__(**kwargs)

        # TODO: Parse settings from phy_config.toml
        data_width: int = 12
        use_ddr: bool = True
        sys_clk_freq: float = self.CPU_CLOCK_RATE
        ddr_clk_freq: float = sys_clk_freq
        iq_sample_rate: float = 4e6

        if use_ddr:
            i_clk_ddr = ClockSignal("sys")
            i_d1 = Signal()
            i_d2 = Signal()
            o_d1 = Signal()
            o_d2 = Signal()
            pads = BlePhyPadDdr(
                i_clk_ddr=i_clk_ddr, i_d1=i_d1, i_d2=i_d2, o_d1=o_d1, o_d2=o_d2
            )

            # Enable loopback
            self.comb += i_d1.eq(o_d1)  # pyright: ignore[reportOperatorIssue]
            self.comb += i_d2.eq(o_d2)
        else:
            i_inphase = Signal(data_width)
            i_quadrature = Signal(data_width)
            o_inphase = Signal(data_width)
            o_quadrature = Signal(data_width)
            pads = BlePhyPad(
                i_inphase=i_inphase,
                i_quadrature=i_quadrature,
                o_inphase=o_inphase,
                o_quadrature=o_quadrature,
            )

            # Enable loopback
            self.comb += i_inphase.eq(
                o_inphase
            )  # pyright: ignore[reportOperatorIssue]
            self.comb += i_quadrature.eq(o_quadrature)

        # BLE PHY ----------------------------------------------------------------------------------
        self.submodules.samble_phy = (  # pyright: ignore[reportAttributeAccessIssue]
            BlePhy(
                platform=self.platform,
                pads=pads,
                data_width=data_width,
                sys_clk_freq=sys_clk_freq,
                ddr_clk_freq=ddr_clk_freq,
                iq_sample_rate=iq_sample_rate,
            )
        )
        self.irq.add("samble_phy")

        # 32.768 kHz timer -------------------------------------------------------------------------
        os_timer_ratio = Fraction(32768, int(sys_clk_freq))
        self.submodules.samble_os_timer = (  # pyright: ignore[reportAttributeAccessIssue]
            Timer(
                multiplier=os_timer_ratio.numerator,
                divider=os_timer_ratio.denominator,
                width=32,
            )
        )
        self.irq.add("samble_os_timer")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="SamBLE PHY SoC simulation target"
    )
    parser.add_argument(
        "--cpu-clock-rate",
        help=(
            "Set perceived RTOS CPU clock rate. Verilator will still see the"
            " clock rate as 1 MHz."
        ),
    )
    args, remaining = parser.parse_known_args()

    if args.cpu_clock_rate:
        BlePhySimSoC.CPU_CLOCK_RATE = float(args.cpu_clock_rate)

    sys.argv = [sys.argv[0], *remaining]
    litex_sim.SimSoC = BlePhySimSoC
    litex_sim.main()
