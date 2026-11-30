#include <string.h>

#include "compiler.h"

Tipo tipo_novo(TipoBase base, int ptr) {
    Tipo t; t.base = base; t.ptr = ptr; return t;
}

Tipo tipo_de_nome(const char* nome) {
    static const struct { const char* n; TipoBase b; } tab[] = {
        {"void", TB_VOID}, {"bool", TB_BOOL}, {"char", TB_CHAR}, {"int", TB_INT},
        {"long", TB_LONG}, {"float", TB_FLOAT}, {"double", TB_DOUBLE},
        {"string", TB_STRING}, {"struct", TB_STRUCT}
    };
    for (unsigned i = 0; i < sizeof(tab) / sizeof(tab[0]); i++)
        if (strcmp(tab[i].n, nome) == 0) return tipo_novo(tab[i].b, 0);
    return tipo_novo(TB_ERRO, 0);
}

static const char* nome_base(TipoBase b) {
    switch (b) {
        case TB_VOID: return "void";     case TB_BOOL: return "bool";
        case TB_CHAR: return "char";     case TB_INT: return "int";
        case TB_LONG: return "long";     case TB_FLOAT: return "float";
        case TB_DOUBLE: return "double"; case TB_STRING: return "string";
        case TB_STRUCT: return "struct"; case TB_ERRO: return "<erro>";
        default: return "-";
    }
}

/* buffers rotativos: permite varios tipo_str() no mesmo printf */
const char* tipo_str(Tipo t) {
    static char buf[8][48];
    static int k = 0;
    char* b = buf[k = (k + 1) % 8];
    b[0] = '\0';
    for (int i = 0; i < t.ptr; i++) strcat(b, "pointer ");
    strcat(b, nome_base(t.base));
    return b;
}

int tipo_igual(Tipo a, Tipo b)      { return a.base == b.base && a.ptr == b.ptr; }
int tipo_eh_erro(Tipo t)            { return t.base == TB_ERRO; }
int tipo_eh_void(Tipo t)            { return t.base == TB_VOID && t.ptr == 0; }
int tipo_eh_inteiro(Tipo t)         { return t.ptr == 0 && (t.base == TB_INT || t.base == TB_LONG); }
int tipo_eh_numerico(Tipo t)        { return t.ptr == 0 && t.base >= TB_INT && t.base <= TB_DOUBLE; }
int tipo_eh_ordenavel(Tipo t)       { return tipo_eh_numerico(t) || (t.ptr == 0 && t.base == TB_CHAR); }

Tipo tipo_promover(Tipo a, Tipo b) { return a.base >= b.base ? a : b; }

int tipo_atribuivel(Tipo d, Tipo o) {
    if (tipo_eh_erro(d) || tipo_eh_erro(o))         return COMPAT_OK;
    if (tipo_igual(d, o))                       return COMPAT_OK;
    if (tipo_eh_numerico(d) && tipo_eh_numerico(o)) return COMPAT_OK;
    
    return COMPAT_NAO;
}