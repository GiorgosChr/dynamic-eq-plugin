# Dynamic EQ: DSP reference

Shared building blocks (filters, detector, oversampler, crossovers, linear-phase convolution) live in [plugin-core](https://github.com/GiorgosChr/plugin-core/blob/main/docs/dsp.md); this page covers how the Dynamic EQ uses them. Measurements are in [test-results.md](test-results.md).

## Band structure

Bands use the same matched state-variable filters as the [Equalizer](https://github.com/GiorgosChr/equalizer-plugin). A dynamic band adds:

1. a detector filter: band pass for a bell, high cut or low cut for the shelves, second order;
2. a peak detector (5 ms fall) and the soft-knee curve of Giannoulis, Massberg and Reiss (JAES 2012) with a 6 dB knee;
3. attack and release smoothing of the gain in decibels.

The band's gain is `gain + range * reduction / |range|`, so a positive range boosts by the amount a compressor would have cut.

## Redesign

Every 16 samples a moving band is redesigned from its momentary gain, and the filter interpolates linearly, sample by sample, to the new coefficients. The state-variable form stays stable under such modulation. A band at rest with 0 dB is an exact wire.

Bands are in series. The detector of band *n* hears the output of band *n-1*, as if separate plugins were chained; with an external key all bands hear the unprocessed key.

## Shared conventions

- Processing is 64 bit, in blocks of at most 64 samples cut on a grid that starts with the stream. Results therefore do not depend on the host's buffer size.
- Parameter changes are smoothed; nothing allocates, locks or waits on the audio thread.
- Bypass crossfades to a dry signal with the same latency.
- Input that is not a finite number is replaced by silence.
