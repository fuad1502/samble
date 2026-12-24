#!/usr/bin/env python3

from migen import *  # pyright: ignore[reportWildcardImportFromLibrary]

from litex.tools import litex_sim

from ble_phy import BlePhy, BlePhyPad, BlePhyPadDdr
from timer import Timer


class BlePhySimSoC(litex_sim.SimSoC):
    def __init__(self, use_ddr: bool = True, data_width: int = 12, **kwargs):
        super().__init__(**kwargs)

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
            i_inphase = Signal(max=2**data_width - 1)
            i_quadrature = Signal(max=2**data_width - 1)
            o_inphase = Signal(max=2**data_width - 1)
            o_quadrature = Signal(max=2**data_width - 1)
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
            BlePhy(platform=self.platform, pads=pads, data_width=data_width)
        )
        self.irq.add("samble_phy")

        # 32.768 kHz timer -------------------------------------------------------------------------
        self.submodules.samble_os_timer = (  # pyright: ignore[reportAttributeAccessIssue]
            Timer(multiplier=512, divider=15625, width=32)
        )
        self.irq.add("samble_os_timer")


if __name__ == "__main__":
    litex_sim.SimSoC = BlePhySimSoC
    litex_sim.main()
