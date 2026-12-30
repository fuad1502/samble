import math
from pathlib import Path
from dataclasses import dataclass

from clock_enable import ClockEnable

from migen import *  # pyright: ignore[reportWildcardImportFromLibrary]

from litex.gen import *
from litex.soc.doc.csr import EventManager, EventSourcePulse
from litex.soc.interconnect.csr import *


@dataclass
class BlePhyPadDdr:
    i_clk_ddr: ClockSignal
    o_d1: Signal
    o_d2: Signal
    i_d1: Signal
    i_d2: Signal


@dataclass
class BlePhyPad:
    i_inphase: Signal
    i_quadrature: Signal
    o_inphase: Signal
    o_quadrature: Signal


class BlePhy(LiteXModule):
    def __init__(
        self,
        platform,
        pads: BlePhyPad | BlePhyPadDdr,
        data_width=12,
        sys_clk_freq=100e6,
        ddr_clk_freq=100e6,  # TODO: When `use_emulator` is not set, this must be fixed to 64 MHz
        iq_sample_rate=20e6,
        buffer_depth: int = 1020,
        use_emulator: bool = True,
    ):
        if isinstance(pads, BlePhyPadDdr):
            assert pads.o_d1.nbits == 1
            assert pads.o_d2.nbits == 1
            assert pads.i_d1.nbits == 1
            assert pads.i_d2.nbits == 1
        else:
            assert pads.o_inphase.nbits == data_width
            assert pads.o_quadrature.nbits == data_width
            assert pads.i_inphase.nbits == data_width
            assert pads.i_quadrature.nbits == data_width

        # Add SystemVerilog sources
        verilator_file = (
            Path(__file__).resolve().parent / ".." / "phy" / "ble_phy.f"
        )

        with open(verilator_file, "r") as f:
            paths = f.readlines()
            for path in paths:
                platform.add_source(path.strip())

        # RX configuration registers
        self.aa = CSRStorage(
            32,
            reset=0x8E89BED6,
            description="Sets access address to match with.",
        )
        self.ch_idx = CSRStorage(
            6, reset=39, description="Sets channel index to listen to."
        )
        self.abort = CSRStorage(
            1,
            reset=0,
            description=(
                "Aborts currently receiving packet & blocks new packets from"
                " filling the buffer when set to 1. Set to 0 to resume"
                " reception."
            ),
        )

        # Received PDU registers
        buffer_addr_width = math.ceil(math.log2(buffer_depth))
        self.rx_payload_buf_ptr = CSRStorage(
            buffer_addr_width,
            reset=0,
            description=(
                "Sets payload buffer read address. Address wraps around"
                f" {buffer_depth}."
            ),
        )
        self.rx_payload_buf_head_ptr = CSRStatus(
            buffer_addr_width,
            description=(
                "Payload buffer address of the first payload byte of the oldest"
                " packet."
            ),
        )
        self.rx_payload_buf_data = CSRStatus(
            8, description="Payload buffer data at the read address."
        )
        self.rx_payload_buf_pop = CSRStorage(
            1,
            description="Pop oldest packet from all buffers when written.",
        )
        self.rx_header = CSRStatus(
            16, description="PDU header of the oldest received packet."
        )
        self.rx_timestamp = CSRStatus(
            64,
            description=(
                "Access address match timestamp of the oldest received packet"
                " in microseconds since reset."
            ),
        )
        self.rx_aa = CSRStatus(
            32,
            description="Matched access address of the oldest received packet.",
        )
        self.rx_metadata = CSRStatus(
            fields=[
                CSRField(
                    "valid",
                    1,
                    offset=0,
                    description=(
                        "Sets to 1 when CRC is received and matched, sets to 0"
                        " otherwise."
                    ),
                ),
                CSRField(
                    "pdu_len",
                    8,
                    offset=8,
                    description=(
                        "The number of bytes contained in the payload buffer"
                        " that corresponds to the oldest packet. Note that it"
                        " might be different than the length specified in PDU"
                        " header when the valid bit is not set to 1."
                    ),
                ),
                CSRField(
                    "ch_idx",
                    6,
                    offset=16,
                    description=(
                        "The receiver channel index of the oldest packet."
                    ),
                ),
            ],
        )

        # Interrupt registers
        self.ev = EventManager()
        self.ev.pdu_detect = EventSourcePulse(
            description=(
                "Interrupt fired when a whole packet is received or is aborted"
                " after its header arrived (with valid = 0). Note: if a packet"
                " is buffered, the interrupt will fire only when it becomes the"
                " oldest packet."
            )
        )
        self.ev.header_detect = EventSourcePulse(
            description=(
                "Interrupt fired when a PDU header is received. Note: if a"
                " packet is buffered, the interrupt will fire only when it"
                " becomes the oldest packet."
            )
        )
        self.ev.finalize()

        # Clock enable
        if isinstance(pads, BlePhyPadDdr):
            period = 16 * sys_clk_freq / ddr_clk_freq
        else:
            period = sys_clk_freq / iq_sample_rate
        clk_en = ClockEnable(period=int(period))
        self.submodules += clk_en  # pyright: ignore[reportOperatorIssue]

        # Emulator
        if use_emulator and isinstance(pads, BlePhyPadDdr):
            self.specials += Instance(  # pyright: ignore[reportOperatorIssue]
                "ble_phy_IQEmulatorDDR",
                o_o_d1=pads.o_d1,
                o_o_d2=pads.o_d2,
                i_i_clk_ddr=pads.i_clk_ddr,
                i_i_clk=ClockSignal("sys"),
                i_i_rst=~ResetSignal("sys"),
                i_i_clk_en=clk_en.ce,
            )
        elif use_emulator and isinstance(pads, BlePhyPad):
            self.specials += Instance(  # pyright: ignore[reportOperatorIssue]
                "ble_phy_IQEmulator",
                o_o_inphase=pads.o_inphase,
                o_o_quadrature=pads.o_quadrature,
                i_i_clk=ClockSignal("sys"),
                i_i_rst=~ResetSignal("sys"),
                i_i_clk_en=clk_en.ce,
            )

        # BLE PHY Top
        if isinstance(pads, BlePhyPadDdr):
            self.specials += Instance(  # pyright: ignore[reportOperatorIssue]
                "ble_phy_TopDDR",
                i_i_d1=pads.i_d1,
                i_i_d2=pads.i_d2,
                i_i_clk_ddr=pads.i_clk_ddr,
                i_i_aa=self.aa.storage,
                i_i_ch_idx=self.ch_idx.storage,
                i_i_abort=self.abort.storage,
                o_o_header=self.rx_header.status,
                o_o_timestamp=self.rx_timestamp.status,
                o_o_aa=self.rx_aa.status,
                o_o_ch_idx=self.rx_metadata.fields.ch_idx,  # pyright: ignore[reportAttributeAccessIssue]
                o_o_valid=self.rx_metadata.fields.valid,  # pyright: ignore[reportAttributeAccessIssue]
                o_o_pdu_len=self.rx_metadata.fields.pdu_len,  # pyright: ignore[reportAttributeAccessIssue]
                o_o_header_detect=self.ev.header_detect.trigger,
                o_o_pdu_detect=self.ev.pdu_detect.trigger,
                i_i_buf_read_ptr=self.rx_payload_buf_ptr.storage,
                o_o_buf_read_data=self.rx_payload_buf_data.status,
                o_o_buf_head_ptr=self.rx_payload_buf_head_ptr.status,
                i_i_buf_pop=self.rx_payload_buf_pop.wr_stb,
                i_i_clk=ClockSignal("sys"),
                i_i_rst=~ResetSignal("sys"),
            )
        else:
            self.specials += Instance(  # pyright: ignore[reportOperatorIssue]
                "ble_phy_Top",
                i_i_inphase=pads.i_inphase,
                i_i_quadrature=pads.i_quadrature,
                i_i_aa=self.aa.storage,
                i_i_ch_idx=self.ch_idx.storage,
                i_i_abort=self.abort.storage,
                o_o_header=self.rx_header.status,
                o_o_timestamp=self.rx_timestamp.status,
                o_o_aa=self.rx_aa.status,
                o_o_ch_idx=self.rx_metadata.fields.ch_idx,  # pyright: ignore[reportAttributeAccessIssue]
                o_o_valid=self.rx_metadata.fields.valid,  # pyright: ignore[reportAttributeAccessIssue]
                o_o_pdu_len=self.rx_metadata.fields.pdu_len,  # pyright: ignore[reportAttributeAccessIssue]
                o_o_header_detect=self.ev.header_detect.trigger,
                o_o_pdu_detect=self.ev.pdu_detect.trigger,
                i_i_buf_read_ptr=self.rx_payload_buf_ptr.storage,
                o_o_buf_read_data=self.rx_payload_buf_data.status,
                o_o_buf_head_ptr=self.rx_payload_buf_head_ptr.status,
                i_i_buf_pop=self.rx_payload_buf_pop.wr_stb,
                i_i_clk=ClockSignal("sys"),
                i_i_rst=~ResetSignal("sys"),
                i_i_clk_en=clk_en.ce,
            )
