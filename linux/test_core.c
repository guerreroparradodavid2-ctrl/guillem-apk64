#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "jni.h"
#include "font.h"
void Java_com_shute_guillem_Native_init(JNIEnv *env, jclass c);
void Java_com_shute_guillem_Native_restart(JNIEnv *env, jclass c);
void Java_com_shute_guillem_Native_frame(JNIEnv *env, jclass c, jfloat dt, jfloat mx, jfloat mz, jboolean jp, jboolean jh, jboolean run, jfloat dyaw, jfloat dpitch, jboolean title, jintArray out);
jint Java_com_shute_guillem_Native_gems(JNIEnv *env, jclass c);
static void set_region(JNIEnv *env, jintArray arr, jint s, jint l, const jint *b) { memcpy(arr + s, b, l * 4); }
static const struct JNIN jni_tabla = { set_region };
static JNIEnv envobj = &jni_tabla;
int main(int argc, char **argv) {
    static int out[160 * 120];
    Java_com_shute_guillem_Native_init(&envobj, 0);
    Java_com_shute_guillem_Native_restart(&envobj, 0);
    for (int i = 0; i < 120; i++) Java_com_shute_guillem_Native_frame(&envobj, 0, 0.016f, 0, 1, 0, 0, 0, 0, 0, 0, out);
    FILE *f = fopen(argv[1], "wb"); fprintf(f, "P6\n160 120\n255\n");
    for (int i = 0; i < 160 * 120; i++) { fputc((out[i] >> 16) & 255, f); fputc((out[i] >> 8) & 255, f); fputc(out[i] & 255, f); }
    fclose(f);
    FILE *g = fopen(argv[2], "wb"); fprintf(g, "P5\n128 8\n255\n");
    const char *t = "GEMAS 0123/54 ALTURA 9M";
    unsigned char buf[8][128]; memset(buf, 0, sizeof buf); int cx = 0;
    for (const char *p = t; *p; p++) { const unsigned char *gl = font_glyph(*p); for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) if (gl[r] & (4 >> c)) buf[r][cx + c] = 255; cx += 4; }
    fwrite(buf, 1, sizeof buf, g); fclose(g);
    return 0;
}
