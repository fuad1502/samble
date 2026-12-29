from litex.gen import If, LiteXModule, Signal
from litex.soc.integration.doc import EventManager
from litex.soc.interconnect.csr import CSRStatus, CSRStorage
from litex.soc.interconnect.csr_eventmanager import EventSourcePulse


class Timer(LiteXModule):
    def __init__(
        self, multiplier: int = 128, divider: int = 390625, width: int = 32
    ):
        assert divider > multiplier

        # Registers
        self.counter = CSRStatus(width)
        self.compare = CSRStorage(width)
        self.trigger = CSRStorage(1)

        # Interrupts
        self.ev = EventManager()
        self.ev.cmp = EventSourcePulse()
        self.ev.finalize()

        # Internal signals
        accumulator = Signal(max=divider)
        counter = Signal(width)

        # Logic
        self.sync += [
            If(
                accumulator >= (divider - multiplier),
                accumulator.eq(accumulator - (divider - multiplier)),
                counter.eq(counter + 1),
            ).Else(accumulator.eq(accumulator + multiplier)),
            self.counter.status.eq(counter),
            If(
                (self.trigger.wr_stb == 1)
                | (
                    (counter == self.compare.storage)
                    & (self.counter.status != counter)
                ),
                self.ev.cmp.trigger.eq(1),
            ).Else(self.ev.cmp.trigger.eq(0)),
        ]  # pyright: ignore[reportOperatorIssue]
