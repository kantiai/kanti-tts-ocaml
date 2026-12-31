#include <caml/alloc.h>
#include <caml/callback.h>
#include <caml/fail.h>
#include <caml/memory.h>
#include <caml/mlvalues.h>
#include <caml/threads.h>

#include "kanti.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void raise_kanti_error(int err) {
    const value *exn = caml_named_value("Kanti.Error");
    if (exn != NULL) {
        value args[2];
        args[0] = Val_int(err);
        args[1] = caml_copy_string(kanti_strerror(err));
        caml_raise_with_args(*exn, 2, args);
    }
    caml_failwith(kanti_strerror(err));
}

CAMLprim value caml_kanti_version(value unit) {
    CAMLparam1(unit);
    CAMLreturn(caml_copy_string(kanti_version()));
}

CAMLprim value caml_kanti_say_pcm(value vtext, value vseed) {
    CAMLparam2(vtext, vseed);
    CAMLlocal1(res);

    const char *text = String_val(vtext);
    size_t tlen = caml_string_length(vtext);
    char *copy = (char *)malloc(tlen + 1);
    if (!copy) caml_raise_out_of_memory();
    memcpy(copy, text, tlen);
    copy[tlen] = '\0';
    uint32_t seed = (uint32_t)Int32_val(vseed);

    int16_t *pcm = NULL;
    size_t len = 0;
    caml_release_runtime_system();
    int err = kanti_say(copy, seed, &pcm, &len);
    caml_acquire_runtime_system();
    free(copy);

    if (err != KANTI_OK) {
        kanti_free(pcm);
        raise_kanti_error(err);
    }

    size_t nbytes = len * sizeof(int16_t);
    res = caml_alloc_string(nbytes);
    if (nbytes > 0) memcpy(Bytes_val(res), pcm, nbytes);
    kanti_free(pcm);
    CAMLreturn(res);
}

CAMLprim value caml_kanti_wav(value vtext, value vseed) {
    CAMLparam2(vtext, vseed);
    CAMLlocal1(res);

    const char *text = String_val(vtext);
    size_t tlen = caml_string_length(vtext);
    char *copy = (char *)malloc(tlen + 1);
    if (!copy) caml_raise_out_of_memory();
    memcpy(copy, text, tlen);
    copy[tlen] = '\0';
    uint32_t seed = (uint32_t)Int32_val(vseed);

    uint8_t *wav = NULL;
    size_t len = 0;
    caml_release_runtime_system();
    int err = kanti_wav(copy, seed, &wav, &len);
    caml_acquire_runtime_system();
    free(copy);

    if (err != KANTI_OK) {
        kanti_free(wav);
        raise_kanti_error(err);
    }

    res = caml_alloc_string(len);
    if (len > 0) memcpy(Bytes_val(res), wav, len);
    kanti_free(wav);
    CAMLreturn(res);
}

CAMLprim value caml_kanti_wav_to_file(value vtext, value vpath, value vseed) {
    CAMLparam3(vtext, vpath, vseed);
    const char *text = String_val(vtext);
    const char *path = String_val(vpath);
    uint32_t seed = (uint32_t)Int32_val(vseed);
    int err = kanti_wav_to_file(text, seed, path);
    if (err != KANTI_OK) raise_kanti_error(err);
    CAMLreturn(Val_unit);
}

typedef struct {
    value cb;
    int had_exn;
    value exn_val;
} ocaml_stream_ctx;

static int ocaml_stream_trampoline(const int16_t *pcm, size_t count, void *user) {
    ocaml_stream_ctx *ctx = (ocaml_stream_ctx *)user;
    if (count == 0) return 0;
    size_t nbytes = count * sizeof(int16_t);
    value chunk = caml_alloc_string(nbytes);
    memcpy(Bytes_val(chunk), pcm, nbytes);
    value ret = caml_callback2_exn(ctx->cb, chunk, Val_int((intnat)count));
    if (Is_exception_result(ret)) {
        ctx->had_exn = 1;
        ctx->exn_val = Extract_exception(ret);
        return 1;
    }
    return Bool_val(ret) ? 0 : 1;
}

CAMLprim value caml_kanti_stream(value vtext, value vseed, value vcb) {
    CAMLparam3(vtext, vseed, vcb);
    const char *text = String_val(vtext);
    size_t tlen = caml_string_length(vtext);
    char *copy = (char *)malloc(tlen + 1);
    if (!copy) caml_raise_out_of_memory();
    memcpy(copy, text, tlen);
    copy[tlen] = '\0';
    uint32_t seed = (uint32_t)Int32_val(vseed);

    ocaml_stream_ctx ctx;
    ctx.cb = vcb;
    ctx.had_exn = 0;
    ctx.exn_val = Val_unit;
    caml_register_generational_global_root(&ctx.cb);

    int r = kanti_stream(copy, seed, ocaml_stream_trampoline, &ctx);
    caml_remove_generational_global_root(&ctx.cb);
    free(copy);

    if (ctx.had_exn) caml_raise(ctx.exn_val);
    if (r < 0) raise_kanti_error(r);
    CAMLreturn(Val_int(r));
}
