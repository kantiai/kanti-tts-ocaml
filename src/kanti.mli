val sample_rate : int
val default_seed : int32
val hop : int

exception Error of int * string

val version : unit -> string
val say_pcm : ?seed:int32 -> string -> bytes
val wav : ?seed:int32 -> string -> bytes
val wav_to_file : ?seed:int32 -> string -> string -> unit
val stream : ?seed:int32 -> string -> (bytes -> int -> bool) -> int
