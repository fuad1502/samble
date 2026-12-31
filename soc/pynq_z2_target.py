#!/usr/bin/env python3

# NOTE: File skeleton taken from `litex_boards/targets/tul_pynq_z2.py`

from migen import *  # pyright: ignore[reportWildcardImportFromLibrary]

from fractions import Fraction

from litex.build.io import DDROutput
from litex.gen import *

from litex.soc.interconnect.stream import AsyncFIFO
from litex_boards.platforms import tul_pynq_z2

from litex.build.generic_platform import (
    Pins,
    Subsignal,
    IOStandard,
    GenericPlatform,
)

from litex.soc.cores.clock import *
from litex.soc.integration.soc import *
from litex.soc.integration.builder import *
from litex.soc.cores.led import LedChaser

from ble_phy import BlePhy, BlePhyPad, BlePhyPadDdr
from clock_enable import ClockEnable
from timer import Timer

front_end_pmod = [
    (
        "front_end_pmod",
        0,
        Subsignal("tx_clk", Pins("pmoda:0")),
        Subsignal("tx_data", Pins("pmoda:2")),
        Subsignal("rx_clk", Pins("pmoda:4")),
        Subsignal("rx_data", Pins("pmoda:6")),
        Subsignal("mosi", Pins("pmoda:1")),
        Subsignal("miso", Pins("pmoda:3")),
        Subsignal("sck", Pins("pmoda:5")),
        Subsignal("csn", Pins("pmoda:7")),
        IOStandard("LVCMOS33"),
    )
]


class FrontEnd(Module):
    def __init__(self, platform: GenericPlatform, pads):
        # Output
        self.rx_d1 = Signal()
        self.rx_d2 = Signal()

        # Input
        self.tx_d1 = Signal()
        self.tx_d2 = Signal()

        # TX DDR Clock
        tx_ddr_clk = Instance(
            "ODDR",
            p_DDR_CLK_EDGE="SAME_EDGE",
            p_INIT=0,
            i_C=ClockSignal("sys"),  # TODO: Use 64 MHz clock
            i_CE=1,
            i_D1=1,
            i_D2=0,
            i_R=0,
            i_S=0,
            o_Q=pads.tx_clk,
        )
        self.specials += tx_ddr_clk  # pyright: ignore[reportOperatorIssue]

        # TX DDR data
        tx_ddr_data = Instance(
            "ODDR",
            p_DDR_CLK_EDGE="SAME_EDGE",
            p_INIT=0,
            i_C=ClockSignal("sys"),  # TODO: Use 64 MHz clock
            i_CE=1,
            i_D1=self.tx_d1,
            i_D2=self.tx_d2,
            i_R=0,
            i_S=0,
            o_Q=pads.tx_data,
        )
        self.specials += tx_ddr_data  # pyright: ignore[reportOperatorIssue]

        # Set constraints on TX DDR Clock
        platform.add_platform_command(
            "create_generated_clock -name tx_ddr_clk -source [get_pins"
            " {oddr}/C] -divide_by 1 [get_ports {tx_clk}]",
            oddr=tx_ddr_clk,
            tx_clk=pads.tx_clk,
        )

        # AT86RF215 I/Q specification
        ddr_clock_freq = 64e6
        ddr_bit_period = 0.5 / ddr_clock_freq * 1e9
        t_skew_max = 2
        t_skew_min = -1

        # Set constraints on TX DDR Data
        t_setup = ddr_bit_period - t_skew_max
        t_hold = -t_skew_min

        platform.add_platform_command(
            f"set_output_delay -clock tx_ddr_clk -max {t_setup:.3f} [get_ports"
            " {tx_data}]",
            tx_data=pads.tx_data,
        )

        platform.add_platform_command(
            f"set_output_delay -clock tx_ddr_clk -min {-t_hold:.3f} [get_ports"
            " {tx_data}]",
            tx_data=pads.tx_data,
        )

        platform.add_platform_command(
            f"set_output_delay -clock tx_ddr_clk -clock_fall -max {t_setup:.3f}"
            "  -add_delay [get_ports {tx_data}]",
            tx_data=pads.tx_data,
        )

        platform.add_platform_command(
            f"set_output_delay -clock tx_ddr_clk -clock_fall -min {-t_hold:.3f}"
            " -add_delay [get_ports {tx_data}]",
            tx_data=pads.tx_data,
        )

        # RX DDR Data
        self.specials += Instance(
            "IDDR",
            p_DDR_CLK_EDGE="SAME_EDGE_PIPELINED",
            o_Q1=self.rx_d1,
            o_Q2=self.rx_d2,
            i_C=pads.rx_clk,
            i_CE=1,
            i_D=pads.rx_data,
            i_R=0,
            i_S=0,
        )

        # Set constraints on RX DDR Clock
        platform.add_platform_command(
            f"create_clock -name rx_ddr_clk -period {ddr_bit_period * 2:.3f}"
            " [get_ports {rx_clk}]",
            rx_clk=pads.rx_clk,
        )

        # Set constraints on RX DDR Data
        t_arrive_max = ddr_bit_period / 2 - t_skew_min
        t_arrive_min = ddr_bit_period / 2 - t_skew_max

        platform.add_platform_command(
            f"set_input_delay -clock rx_ddr_clk -max {t_arrive_max:.3f}"
            " [get_ports {rx_data}]",
            rx_data=pads.rx_data,
        )

        platform.add_platform_command(
            f"set_input_delay -clock rx_ddr_clk -min {t_arrive_min:.3f}"
            " [get_ports {rx_data}]",
            rx_data=pads.rx_data,
        )

        platform.add_platform_command(
            "set_input_delay -clock rx_ddr_clk -clock_fall -max"
            f" {t_arrive_max:.3f} -add_delay [get_ports {{rx_data}}]",
            rx_data=pads.rx_data,
        )

        platform.add_platform_command(
            "set_input_delay -clock rx_ddr_clk -clock_fall -min"
            f" {t_arrive_min:.3f} -add_delay [get_ports {{rx_data}}]",
            rx_data=pads.rx_data,
        )


# CRG ----------------------------------------------------------------------------------------------


class _CRG(LiteXModule):
    def __init__(self, platform, sys_clk_freq, use_ps7_clk=False):
        self.rst = Signal()
        self.cd_sys = ClockDomain()

        # # #

        if use_ps7_clk:
            assert sys_clk_freq == 100e6
            self.comb += ClockSignal("sys").eq(
                ClockSignal("ps7")
            )  # pyright: ignore[reportOperatorIssue]
            self.comb += ResetSignal("sys").eq(
                ResetSignal("ps7") | self.rst
            )  # pyright: ignore[reportOperatorIssue]
        else:
            self.pll = pll = S7PLL(speedgrade=-1)
            self.comb += pll.reset.eq(  # pyright: ignore[reportOperatorIssue]
                self.rst
            )  # ensure that ethernet is connected otherwise the CPU will reset every 2-3 seconds
            pll.register_clkin(platform.request("clk125"), 125e6)
            pll.create_clkout(self.cd_sys, sys_clk_freq)
            platform.add_false_path_constraints(
                self.cd_sys.clk, pll.clkin
            )  # Ignore sys_clk to pll.clkin path created by SoC's rst.


# BaseSoC ------------------------------------------------------------------------------------------


class BaseSoC(SoCCore):
    def __init__(
        self,
        use_ddr=True,
        data_width=12,
        sys_clk_freq=50e6,
        ddr_clk_freq=50e6,
        iq_sample_rate=4e6,
        use_ps7_uart=True,
        **kwargs,
    ):
        platform = tul_pynq_z2.Platform()

        # CRG --------------------------------------------------------------------------------------
        self.crg = _CRG(platform, sys_clk_freq)

        # SoCCore ----------------------------------------------------------------------------------
        if use_ps7_uart:
            # Route the LiteX UART to the PS7 EMIO UART1. The PS7 is initialized after
            # bitstream loading by bridge_uart.tcl, which also bridges PS UART0 (the onboard
            # USB-UART) to UART1. See soc/openocd/bridge_uart.tcl.
            uart_pads = Record([("tx", 1), ("rx", 1)])
            kwargs["uart_name"] = "serial"
        else:
            # Use the Pmod USB-UART adapter on JB.
            uart_pads = None
            if kwargs.get("uart_name", "serial") == "serial":
                kwargs["uart_name"] = "usb_uart"
        SoCCore.__init__(
            self,
            platform,
            sys_clk_freq,
            ident="LiteX SoC on Pynq Z2",
            uart_pads=uart_pads,
            **kwargs,
        )

        # Zynq7000 Integration ---------------------------------------------------------------------
        if kwargs.get("cpu_type", None) == "zynq7000":
            raise NotImplementedError

        # PS7 EMIO UART ----------------------------------------------------------------------------
        if use_ps7_uart:
            self.specials += Instance(  # pyright: ignore[reportOperatorIssue]
                "PS7",
                o_EMIOUART1TX=uart_pads.rx,  # pyright: ignore[reportAttributeAccessIssue, reportOptionalMemberAccess]
                i_EMIOUART1RX=uart_pads.tx,  # pyright: ignore[reportAttributeAccessIssue, reportOptionalMemberAccess]
                i_EMIOUART1CTSN=0,
                i_EMIOUART1DCDN=0,
                i_EMIOUART1DSRN=0,
                i_EMIOUART1RIN=0,
            )

        # BLE PHY Pad ------------------------------------------------------------------------------
        if use_ddr:
            i_clk_ddr = ClockSignal("sys")
            assert (
                ddr_clk_freq == sys_clk_freq
            )  # TODO: use 64 MHz for DDR clock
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
                platform=platform,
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

        # Front End PMOD ---------------------------------------------------------------------------
        platform.add_extension(front_end_pmod)
        front_end_pmod_pads = platform.request("front_end_pmod")
        front_end = FrontEnd(platform=platform, pads=front_end_pmod_pads)
        self.comb += front_end.tx_d1.eq(
            0
        )  # pyright: ignore[reportOperatorIssue]
        self.comb += front_end.tx_d2.eq(1)
        self.submodules += front_end  # pyright: ignore[reportOperatorIssue]


# Build --------------------------------------------------------------------------------------------


def main():
    from litex.build.parser import LiteXArgumentParser
    from litex_boards.extensions.pmod import add_pmod_args, add_pmods

    parser = LiteXArgumentParser(
        platform=tul_pynq_z2.Platform, description="LiteX SoC on Pynq Z2."
    )
    parser.add_target_argument(
        "--use-usb-uart",
        action="store_true",
        help="Use the Pmod USB-UART on JB instead of the PS7 EMIO UART.",
    )
    parser.add_argument(
        "--cpu-clock-rate",
        default=50e6,
        help="Set CPU clock rate",
    )
    add_pmod_args(parser)
    args = parser.parse_args()

    # TODO: Parse settings from phy_config.toml
    soc = BaseSoC(
        use_ddr=True,
        data_width=12,
        sys_clk_freq=float(args.cpu_clock_rate),
        ddr_clk_freq=float(args.cpu_clock_rate),
        iq_sample_rate=4e6,
        use_ps7_uart=not args.use_usb_uart,
        **parser.soc_argdict,
    )
    add_pmods(soc, args.pmod)
    builder = Builder(soc, **parser.builder_argdict)
    if args.build:
        builder.build(**parser.toolchain_argdict)

    if args.load:
        prog = soc.platform.create_programmer()
        prog.load_bitstream(
            builder.get_bitstream_filename(mode="sram"), device=1
        )


if __name__ == "__main__":
    main()
