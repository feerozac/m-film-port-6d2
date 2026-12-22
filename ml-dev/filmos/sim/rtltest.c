/* rtltest: a line of Arabic put in the order it is seen (fos_gfx.c rtl_visual), against what Unicode's
 * rules give for the texts M-Film draws: numbers, film names such as "800T", brackets.   ./out/rtltest */
#include <stdio.h>
#include <string.h>
#include "../fos_gfx.c"

/* two Arabic letters, as a language's file has them: meem (initial) and noon (final) */
#define A "\xEF\xBB\xA3"
#define B "\xEF\xBB\xA6"

static int check(const char *in, const char *want)
{
    char out[RTL_BYTES + 8];
    rtl_visual(in, out);
    int ok = !strcmp(out, want);
    if (!ok) printf("rtl differs: [%s] gives [%s], want [%s]\n", in, out, want);
    return ok;
}

int main()
{
    int ok = 1;
    ok &= check(A B " 14 " A B " 36", "36 " B A " 14 " B A);
    ok &= check("800T " T_DOT " 14 " A B " 36", "36 " B A " 800T " T_DOT " 14");   /* "%s · %d of %d" */
    ok &= check(A B " 800T", "800T " B A);
    ok &= check("CineStill 800T " A B, B A " CineStill 800T");
    ok &= check("ISO 400 " A B, B A " ISO 400");
    ok &= check("HP5 " A B, B A " HP5");
    ok &= check(A B " (12)", "(12) " B A);
    ok &= check(A B " 75%", "75% " B A);
    ok &= check(A B " 3/36 " A, A " 3/36 " B A);
    ok &= check(A B " 400T" T_DOT "12", "400T" T_DOT "12 " B A);
    printf("rtl == unicode: %s\n", ok ? "yes" : "no");
    return !ok;
}
