let fnv1a_bytes ?(init = 2166136261L) ?(offset = 0) buf =
  let len = Bytes.length buf in
  let rec loop i sum =
    if i >= len then sum
    else
      let b = Int64.of_int (Char.code (Bytes.get buf i)) in
      let next = Int64.logand (Int64.mul (Int64.logxor sum b) 16777619L) 0xFFFFFFFFL in
      loop (i + 1) next
  in
  loop offset init

let read_lines path =
  let ic = open_in path in
  let rec loop acc =
    match input_line ic with
    | line ->
        let n = String.length line in
        let clean = if n > 0 && line.[n - 1] = '\r' then String.sub line 0 (n - 1) else line in
        loop (clean :: acc)
    | exception End_of_file ->
        close_in ic;
        List.rev acc
  in
  loop []

let () =
  assert (Kanti.sample_rate = 24000);
  assert (Kanti.default_seed = 0x5EED1234l);

  (* Empty text error *)
  (try
     ignore (Kanti.say_pcm "   \t\n");
     failwith "expected Kanti.Error"
   with Kanti.Error (code, _) -> assert (code = -2));

  (* Early abort *)
  let abort_calls = ref 0 in
  (try
     ignore (Kanti.stream "Hello, welcome to Kanti." (fun _ _ -> incr abort_calls; false));
     failwith "expected Kanti.Error on abort"
   with Kanti.Error (code, _) -> assert (code = -5 && !abort_calls = 1));

  let sent_path = if Array.length Sys.argv > 1 then Sys.argv.(1) else "../test/sentences.txt" in
  let exp_path = if Array.length Sys.argv > 2 then Sys.argv.(2) else "../test/expected.txt" in
  let sentences = read_lines sent_path in
  let expected = read_lines exp_path in
  assert (List.length sentences = 50 && List.length expected = 50);

  List.iter2
    (fun line eline ->
      let idx, exp_n, exp_h = Scanf.sscanf eline "%d %d %Lu" (fun a b c -> (a, b, c)) in

      let pcm = Kanti.say_pcm line in
      if Bytes.length pcm <> exp_n * 2 || fnv1a_bytes pcm <> exp_h then
        failwith (Printf.sprintf "say_pcm mismatch line %d" idx);

      let sh = ref 2166136261L in
      let sn =
        Kanti.stream line (fun chunk _ ->
            sh := fnv1a_bytes ~init:!sh chunk;
            true)
      in
      if sn <> exp_n || !sh <> exp_h then
        failwith (Printf.sprintf "stream mismatch line %d" idx);

      let w = Kanti.wav line in
      if Bytes.length w <> 44 + exp_n * 2 || Bytes.sub_string w 0 4 <> "RIFF"
         || fnv1a_bytes ~offset:44 w <> exp_h
      then failwith (Printf.sprintf "wav mismatch line %d" idx))
    sentences expected;

  Printf.printf "kanti-ocaml: 50 of 50 sentences match sample for sample (libkanti %s)\n"
    (Kanti.version ())
