from litex.gen import If, LiteXModule, Signal


class ClockEnable(LiteXModule):
    def __init__(self, period):
        # Outputs
        self.ce = Signal()

        # Internal signals
        count = Signal(max=period)

        # Logic
        self.comb += self.ce.eq(
            count == period - 1
        )  # pyright: ignore[reportOperatorIssue]
        self.sync += [
            If(self.ce, count.eq(0)).Else(count.eq(count + 1))
        ]  # pyright: ignore[reportOperatorIssue]
