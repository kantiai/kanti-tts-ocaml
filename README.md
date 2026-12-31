# Kanti TTS for OCaml

**A small English voice that speaks offline, 254 KB.** Text to speech (TTS) for OCaml programs with the engine and the voice compiled in. No server, no API key and no model to download.

[![Type a sentence and hear it made in your browser](https://raw.githubusercontent.com/kantiai/kanti-tts/main/assets/card.png)](https://kantiai.com/?utm_source=opam&utm_medium=listing)

[Hear it at kantiai.com](https://kantiai.com/?utm_source=opam&utm_medium=listing) · [All toolkits](https://github.com/kantiai/kanti-sdk) · [A voice of your own](https://kantiai.com/for-products/)

```sh
opam pin add kanti_tts https://github.com/kantiai/kanti-tts-ocaml.git#v1.0.1
```

```ocaml
let () = Kanti.wav_to_file "Your coffee is ready." "kanti.wav"
```

In your `dune` file use `(libraries kanti_tts)`. It needs OCaml 4.14 or later.

## Functions

- `Kanti.wav_to_file ?seed text path` writes a WAV file.
- `Kanti.wav ?seed text` returns the WAV as `bytes`.
- `Kanti.say_pcm ?seed text` returns 24 kHz mono 16-bit sound as `bytes`.
- `Kanti.stream ?seed text f` calls `f chunk count` for each block of up to 192 samples. Return `false` to stop. It returns the number of samples.
- Blank text raises `Kanti.Error`.

The runtime lock is released while the voice works, so other threads and domains keep running.

## Test

`dune test` speaks 50 sentences and compares every sample.

## Licence

Apache-2.0 for the code and the voice. Keep `LICENSE`, `NOTICE` and `CMUDICT-LICENSE` with it.
