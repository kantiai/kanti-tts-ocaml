let sample_rate = 24000
let default_seed = 0x5EED1234l
let hop = 192

exception Error of int * string

let () = Callback.register_exception "Kanti.Error" (Error (0, ""))

external raw_version : unit -> string = "caml_kanti_version"
external raw_say_pcm : string -> int32 -> bytes = "caml_kanti_say_pcm"
external raw_wav : string -> int32 -> bytes = "caml_kanti_wav"
external raw_wav_to_file : string -> string -> int32 -> unit = "caml_kanti_wav_to_file"
external raw_stream : string -> int32 -> (bytes -> int -> bool) -> int = "caml_kanti_stream"

let version () = raw_version ()

let say_pcm ?(seed = default_seed) text =
  if String.trim text = "" then raise (Error (-2, "text must not be empty"));
  raw_say_pcm text seed

let wav ?(seed = default_seed) text =
  if String.trim text = "" then raise (Error (-2, "text must not be empty"));
  raw_wav text seed

let wav_to_file ?(seed = default_seed) text path =
  if String.trim text = "" then raise (Error (-2, "text must not be empty"));
  raw_wav_to_file text path seed

let stream ?(seed = default_seed) text on_samples =
  if String.trim text = "" then raise (Error (-2, "text must not be empty"));
  raw_stream text seed on_samples
