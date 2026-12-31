# TODO

This document is meant to be a temporary issue tracker. Later, this should be removed and issues should be tracked in GitHub issues.

- [x] Allow bypassing CIC decimator. This is required to work with the AT86RF215 DDR interface.
- [x] Allow passing system clock frequency from `Makefile`.
- [ ] Allow reading `phy_config.toml` to set the appropriate `iq_sample_rate` and `data_width` on LiteX targets.
- [x] Set appropriate multi-cycle constraint on slow PHY paths. (Fixed through FIR transpose)
- [x] Synthesize 64 Mhz DDR clock for DDR TX.
- [ ] Set constraint multi-bit handshake synchronizer.
- [ ] Allow loop-back testing of the DDR path through DDR pads.
- [ ] Implement SPI controller in PHY
