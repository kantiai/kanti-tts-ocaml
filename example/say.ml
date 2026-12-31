let () =
  let text = if Array.length Sys.argv > 1 then Sys.argv.(1) else "Your coffee is ready." in
  let out = if Array.length Sys.argv > 2 then Sys.argv.(2) else "kanti.wav" in
  Kanti.wav_to_file text out;
  Printf.printf "Wrote %s (kanti %s, %d Hz)\n" out (Kanti.version ()) Kanti.sample_rate
