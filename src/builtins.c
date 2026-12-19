#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "builtins.h"
#include "vm.h"

#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#endif

typedef struct {
    const char *name;
    int arity;
} BuiltinEntry;

static const BuiltinEntry BUILTIN_TABLE[BUILTIN_COUNT] = {
    [BUILTIN_SLEEP] = { "sleep", 1 },
    [BUILTIN_DEBUG] = { "debug", 1 },
    [BUILTIN_JOIN] = { "join", 2 },
    [BUILTIN_SHUFFLE] = { "shuffle", 1 },
    [BUILTIN_POP] = { "pop", 1 },
    [BUILTIN_CLEAR] = { "clear", 1 },
    [BUILTIN_REVERSE] = { "reverse", 1 },
    [BUILTIN_SORT] = { "sort", 1 },
    [BUILTIN_ASSERT] = { "assert", 1 },
    [BUILTIN_REPEAT] = { "repeat", 2 },
    [BUILTIN_REMOVE] = { "remove", 2 },
    [BUILTIN_READ_FILE] = { "readFile", 1 },
    [BUILTIN_WRITE_FILE] = { "writeFile", 2 },
    [BUILTIN_TYPE] = { "type", 1 },
    [BUILTIN_TO_STRING] = { "toString", 1 },
    [BUILTIN_TO_NUMBER] = { "toNumber", 1 },
    [BUILTIN_SIN] = { "sin", 1 },
    [BUILTIN_COS] = { "cos", 1 },
    [BUILTIN_INPUT] = { "input", 0 },
    [BUILTIN_ABS]      = { "abs", 1 },
    [BUILTIN_SQRT]     = { "sqrt", 1 },
    [BUILTIN_POW]      = { "pow", 2 },
    [BUILTIN_FLOOR]    = { "floor", 1 },
    [BUILTIN_CEIL]     = { "ceil", 1 },
    [BUILTIN_ROUND]    = { "round", 1 },
    [BUILTIN_MIN]      = { "min", 2 },
    [BUILTIN_MAX]      = { "max", 2 },
    [BUILTIN_RANDOM]   = { "random", 0 },
    [BUILTIN_SUBSTR]     = { "substr", 3 },
    [BUILTIN_INDEX_OF]   = { "indexOf", 2 },
    [BUILTIN_TO_UPPER]   = { "toUpperCase", 1 },
    [BUILTIN_TO_LOWER]   = { "toLowerCase", 1 },
    [BUILTIN_TRIM]       = { "trim", 1 },
    [BUILTIN_SPLIT]      = { "split", 2 },
    [BUILTIN_CHAR_AT]    = { "charAt", 2 },
    [BUILTIN_REPLACE]    = { "replace", 3 },
};

/* Aliases resolve to the original bytecode IDs and arities. */
static const struct { const char *name; BuiltinId id; } BUILTIN_ALIASES[] = {
    { "exhausted", BUILTIN_SLEEP },
    { "expose", BUILTIN_DEBUG },
    { "get_together", BUILTIN_JOIN },
    { "mix_up", BUILTIN_SHUFFLE },
    { "beg_for_it", BUILTIN_INPUT },
    { "whats_your_type", BUILTIN_TYPE },
    { "dress_as_string", BUILTIN_TO_STRING },
    { "dress_as_number", BUILTIN_TO_NUMBER },
    { "be_naughty", BUILTIN_RANDOM },
    { "smol", BUILTIN_MIN },
    { "thicc", BUILTIN_MAX },
    { "spread", BUILTIN_SPLIT },
    { "swap", BUILTIN_REPLACE },
    { "slice", BUILTIN_SUBSTR },
    { "seek_inside", BUILTIN_INDEX_OF },
    { "shout", BUILTIN_TO_UPPER },
    { "murmur", BUILTIN_TO_LOWER },
    { "clean_the_edges", BUILTIN_TRIM },
    { "touch_at", BUILTIN_CHAR_AT },
    { "pull_out", BUILTIN_POP },
    { "clean_the_mess", BUILTIN_CLEAR },
    { "turn_over", BUILTIN_REVERSE },
    { "get_in_position", BUILTIN_SORT },
    { "be_a_good_boy", BUILTIN_ASSERT },
    { "one_more_time", BUILTIN_REPEAT },
    { "take_it_off", BUILTIN_REMOVE },
    { "peek_inside", BUILTIN_READ_FILE },
    { "leave_a_mark", BUILTIN_WRITE_FILE },
};

bool builtin_lookup(const char *name, BuiltinId *id, int *arity) {
    for (int i = 0; i < BUILTIN_COUNT; i++) {
        if (!strcmp(BUILTIN_TABLE[i].name, name)) {
            *id = (BuiltinId)i;
            *arity = BUILTIN_TABLE[i].arity;
            return true;
        }
    }
    for (size_t i = 0; i < sizeof BUILTIN_ALIASES / sizeof BUILTIN_ALIASES[0]; i++) {
        if (!strcmp(BUILTIN_ALIASES[i].name, name)) {
            *id = BUILTIN_ALIASES[i].id;
            *arity = BUILTIN_TABLE[*id].arity;
            return true;
        }
    }
    return false;
}

const char *builtin_name(BuiltinId id) {
    if (id < 0 || id >= BUILTIN_COUNT) return "<unknown built-in function>";
    return BUILTIN_TABLE[id].name;
}

bool builtin_needs_stack_protection(BuiltinId id) {

    return id == BUILTIN_SPLIT;
}

static bool require_all_numbers(BuiltinId id, Value *args, int argc, FemboyError *err, int line) {
    for (int i = 0; i < argc; i++) {
        if (args[i].type != V_NUM) {
            femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                             "%s() expects a numeric argument #%d, got type %s",
                             builtin_name(id), i + 1, value_type_name(args[i].type));
            return false;
        }
    }
    return true;
}

static bool require_string_arg(BuiltinId id, Value *args, int idx, int argpos, FemboyError *err, int line) {
    if (args[idx].type != V_STR) {
        femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                         "%s() expects a string argument #%d, got type %s",
                         builtin_name(id), argpos, value_type_name(args[idx].type));
        return false;
    }
    return true;
}

/* Only homogeneous arrays of finite numbers or strings may be sorted. */
static void seed_random(void) {
    static bool seeded = false;
    if (!seeded) { srand((unsigned)time(NULL)); seeded = true; }
}

static int compare_values(const void *pa, const void *pb) {
    const Value *a = pa, *b = pb;
    if (a->type == V_NUM) return (a->as.num > b->as.num) - (a->as.num < b->as.num);
    ObjString *sa = AS_STRING(*a), *sb = AS_STRING(*b);
    int n = sa->length < sb->length ? sa->length : sb->length;
    int cmp = memcmp(sa->chars, sb->chars, (size_t)n);
    return cmp ? cmp : (sa->length > sb->length) - (sa->length < sb->length);
}

FemboyStatus builtin_call(struct VM *vm, BuiltinId id, Value *args, int argc, Value *out, FemboyError *err, int line) {
    if (id < 0 || id >= BUILTIN_COUNT) {
        return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                                "unknown built-in function id %d (corrupted bytecode?)", (int)id);
    }

    if (argc != BUILTIN_TABLE[id].arity)
        return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "invalid built-in arity");
    switch (id) {
        case BUILTIN_SLEEP: {
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            double seconds = args[0].as.num;
            if (!isfinite(seconds) || seconds < 0 || seconds > 86400)
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "sleep requires seconds in range 0..86400");
#ifdef _WIN32
            Sleep((DWORD)ceil(seconds * 1000.0));
#else
            time_t whole = (time_t)seconds;
            struct timespec delay = { whole, (long)((seconds - (double)whole) * 1000000000.0) };
            struct timespec remaining;
            while (nanosleep(&delay, &remaining) != 0) {
                if (errno != EINTR)
                    return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "sleep failed");
                delay = remaining;
            }
#endif
            *out = value_nil();
            return FEMBOY_OK;
        }
        case BUILTIN_DEBUG: {
            char *repr = value_to_owned_cstring(args[0]);
            fprintf(stderr, "[%s] %s\n", value_type_name(args[0].type), repr);
            free(repr);
            *out = args[0];
            return FEMBOY_OK;
        }

        case BUILTIN_JOIN: {
            if (args[0].type != V_ARRAY || args[1].type != V_STR)
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "join expects an array of strings and a separator");
            ObjArray *a = AS_ARRAY(args[0]);
            ObjString *sep = AS_STRING(args[1]);
            int len = 0;
            for (int i = 0; i < a->count; i++) {
                if (a->items[i].type != V_STR)
                    return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "join requires an array of strings");
                int item_len = AS_STRING(a->items[i])->length;
                if (item_len > INT_MAX - len || (i && sep->length > INT_MAX - len - item_len))
                    return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "joined string too large");
                len += item_len;
                if (i) len += sep->length;
            }
            char *buf = femboy_malloc((size_t)len + 1);
            size_t pos = 0;
            for (int i = 0; i < a->count; i++) {
                if (i) { memcpy(buf + pos, sep->chars, (size_t)sep->length); pos += sep->length; }
                ObjString *item = AS_STRING(a->items[i]);
                memcpy(buf + pos, item->chars, (size_t)item->length); pos += item->length;
            }
            buf[len] = 0;
            *out = value_str_take(vm, buf, len);
            return FEMBOY_OK;
        }
        case BUILTIN_SHUFFLE: case BUILTIN_POP: case BUILTIN_CLEAR: case BUILTIN_REVERSE:
        case BUILTIN_SORT: case BUILTIN_REMOVE: {
            if (args[0].type != V_ARRAY)
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                                        "%s() expects an array", builtin_name(id));
            ObjArray *a = AS_ARRAY(args[0]);
            *out = args[0];
            if (id == BUILTIN_POP || id == BUILTIN_REMOVE) {
                int index = a->count - 1;
                if (id == BUILTIN_REMOVE) {
                    if (args[1].type != V_NUM || !isfinite(args[1].as.num) ||
                        args[1].as.num < 0 || args[1].as.num >= a->count ||
                        trunc(args[1].as.num) != args[1].as.num)
                        return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "remove index out of bounds");
                    index = (int)args[1].as.num;
                }
                if (index < 0)
                    return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "cannot pop an empty array");
                *out = a->items[index];
                memmove(a->items + index, a->items + index + 1,
                        (size_t)(a->count - index - 1) * sizeof(Value));
                a->count--;
            } else if (id == BUILTIN_CLEAR) {
                a->count = 0;
            } else if (id == BUILTIN_SHUFFLE) {
                seed_random();
                for (int i = a->count - 1; i > 0; i--) {
                    int j = (int)(((double)rand() / ((double)RAND_MAX + 1.0)) * (i + 1.0));
                    Value tmp = a->items[i]; a->items[i] = a->items[j]; a->items[j] = tmp;
                }
            } else if (id == BUILTIN_REVERSE) {
                for (int i = 0, j = a->count - 1; i < j; i++, j--) {
                    Value tmp = a->items[i]; a->items[i] = a->items[j]; a->items[j] = tmp;
                }
            } else if (a->count > 0) {
                ValueType type = a->items[0].type;
                for (int i = 0; i < a->count; i++) {
                    if (a->items[i].type != type || (type != V_NUM && type != V_STR) ||
                        (type == V_NUM && !isfinite(a->items[i].as.num)))
                        return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "sort requires finite numbers or strings of one type");
                }
                qsort(a->items, (size_t)a->count, sizeof(Value), compare_values);
            }
            return FEMBOY_OK;
        }
        case BUILTIN_ASSERT:
            if (!value_truthy(args[0]))
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "assertion failed");
            *out = value_bool(true);
            return FEMBOY_OK;
        case BUILTIN_REPEAT: {
            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            if (args[1].type != V_NUM || !isfinite(args[1].as.num) ||
                args[1].as.num < 0 || args[1].as.num > INT_MAX ||
                trunc(args[1].as.num) != args[1].as.num)
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "repeat expects a nonnegative integer count");
            ObjString *s = AS_STRING(args[0]);
            int count = (int)args[1].as.num;
            if (s->length && count > INT_MAX / s->length)
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "repeated string too large");
            int len = s->length * count;
            char *buf = femboy_malloc((size_t)len + 1);
            if (s->length)
                for (int i = 0; i < count; i++) memcpy(buf + (size_t)i * s->length, s->chars, (size_t)s->length);
            buf[len] = 0;
            *out = value_str_take(vm, buf, len);
            return FEMBOY_OK;
        }
        case BUILTIN_READ_FILE: case BUILTIN_WRITE_FILE: {
            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            ObjString *path = AS_STRING(args[0]);
            if (memchr(path->chars, 0, (size_t)path->length))
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "file path contains a NUL byte");
            if (id == BUILTIN_WRITE_FILE && !require_string_arg(id, args, 1, 2, err, line))
                return FEMBOY_ERR_RUNTIME;
            FILE *f = fopen(path->chars, id == BUILTIN_READ_FILE ? "rb" : "wb");
            if (!f) return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "could not open file");
            if (id == BUILTIN_WRITE_FILE) {
                ObjString *data = AS_STRING(args[1]);
                size_t written = fwrite(data->chars, 1, (size_t)data->length, f);
                int closing = fclose(f);
                if (written != (size_t)data->length || closing != 0)
                    return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "file write failed");
                *out = value_bool(true);
                return FEMBOY_OK;
            }
            size_t len = 0, cap = 4096;
            char *buf = femboy_malloc(cap);
            int c;
            while ((c = fgetc(f)) != EOF) {
                if (c == 0 || len >= INT_MAX - 1) {
                    fclose(f); free(buf);
                    return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "file contains NUL bytes or is too large");
                }
                if (len + 1 >= cap) {
                    cap = cap <= (size_t)INT_MAX / 2 ? cap * 2 : (size_t)INT_MAX;
                    buf = femboy_realloc(buf, cap);
                }
                buf[len++] = (char)c;
            }
            bool bad = ferror(f) != 0;
            if (fclose(f) != 0) bad = true;
            if (bad) {
                free(buf);
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "file read failed");
            }
            buf[len] = 0;
            *out = value_str_take(vm, buf, (int)len);
            return FEMBOY_OK;
        }

        case BUILTIN_TYPE:
            *out = value_str(vm, value_type_name(args[0].type));
            return FEMBOY_OK;
        case BUILTIN_TO_STRING: {
            char *str = value_to_owned_cstring(args[0]);
            *out = value_str(vm, str);
            free(str);
            return FEMBOY_OK;
        }
        case BUILTIN_TO_NUMBER: {
            if (args[0].type == V_NUM) { *out = args[0]; return FEMBOY_OK; }
            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            const char *start = AS_CSTRING(args[0]);
            char *end;
            errno = 0;
            double n = strtod(start, &end);
            if (end == start || *end || errno == ERANGE || !isfinite(n))
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "invalid numeric string");
            *out = value_num(n);
            return FEMBOY_OK;
        }
        case BUILTIN_SIN: case BUILTIN_COS:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            *out = value_num(id == BUILTIN_SIN ? sin(args[0].as.num) : cos(args[0].as.num));
            return FEMBOY_OK;
        case BUILTIN_INPUT: {
            size_t len = 0, cap = 128;
            char *buf = femboy_malloc(cap);
            int c;
            while ((c = getchar()) != EOF && c != '\n') {
                if (len >= INT_MAX - 1) { free(buf); return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "input too long"); }
                if (len + 1 >= cap) { cap *= 2; buf = femboy_realloc(buf, cap); }
                buf[len++] = (char)c;
            }
            if (ferror(stdin)) { free(buf); return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "input failed"); }
            if (c == EOF && len == 0) { free(buf); *out = value_nil(); return FEMBOY_OK; }
            if (len && buf[len-1] == '\r') len--;
            buf[len] = 0;
            *out = value_str_take(vm, buf, (int)len);
            return FEMBOY_OK;
        }

        case BUILTIN_ABS:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            *out = value_num(fabs(args[0].as.num));
            return FEMBOY_OK;

        case BUILTIN_SQRT:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            if (args[0].as.num < 0) {
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                                        "sqrt() is undefined for negative number %g", args[0].as.num);
            }
            *out = value_num(sqrt(args[0].as.num));
            return FEMBOY_OK;

        case BUILTIN_POW:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            *out = value_num(pow(args[0].as.num, args[1].as.num));
            return FEMBOY_OK;

        case BUILTIN_FLOOR:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            *out = value_num(floor(args[0].as.num));
            return FEMBOY_OK;

        case BUILTIN_CEIL:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            *out = value_num(ceil(args[0].as.num));
            return FEMBOY_OK;

        case BUILTIN_ROUND:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;

            *out = value_num(round(args[0].as.num));
            return FEMBOY_OK;

        case BUILTIN_MIN:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            *out = value_num(args[0].as.num < args[1].as.num ? args[0].as.num : args[1].as.num);
            return FEMBOY_OK;

        case BUILTIN_MAX:
            if (!require_all_numbers(id, args, argc, err, line)) return FEMBOY_ERR_RUNTIME;
            *out = value_num(args[0].as.num > args[1].as.num ? args[0].as.num : args[1].as.num);
            return FEMBOY_OK;

        case BUILTIN_RANDOM: {

            seed_random();
            *out = value_num((double)rand() / ((double)RAND_MAX + 1.0));
            return FEMBOY_OK;
        }

        case BUILTIN_SUBSTR: {

            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            if (args[1].type != V_NUM || args[2].type != V_NUM) {
                femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                                 "substr() expects numeric arguments 'start' and 'len'");
                return FEMBOY_ERR_RUNTIME;
            }
            ObjString *s = AS_STRING(args[0]);
            if (!isfinite(args[1].as.num) || !isfinite(args[2].as.num) || args[1].as.num < INT_MIN || args[1].as.num > INT_MAX || args[2].as.num < INT_MIN || args[2].as.num > INT_MAX)
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "substr index out of range");
            int start = (int)args[1].as.num;
            int want_len = (int)args[2].as.num;
            if (start < 0) start = 0;
            if (start > s->length) start = s->length;
            if (want_len < 0) want_len = 0;
            if (want_len > s->length - start) want_len = s->length - start;
            *out = value_str_n(vm, s->chars + start, want_len);
            return FEMBOY_OK;
        }

        case BUILTIN_INDEX_OF: {

            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            if (!require_string_arg(id, args, 1, 2, err, line)) return FEMBOY_ERR_RUNTIME;
            ObjString *hay = AS_STRING(args[0]);
            ObjString *needle = AS_STRING(args[1]);
            if (needle->length == 0) { *out = value_num(0); return FEMBOY_OK; }
            if (needle->length > hay->length) { *out = value_num(-1); return FEMBOY_OK; }
            for (int i = 0; i <= hay->length - needle->length; i++) {
                if (memcmp(hay->chars + i, needle->chars, (size_t)needle->length) == 0) {
                    *out = value_num(i);
                    return FEMBOY_OK;
                }
            }
            *out = value_num(-1);
            return FEMBOY_OK;
        }

        case BUILTIN_TO_UPPER:
        case BUILTIN_TO_LOWER: {
            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            ObjString *s = AS_STRING(args[0]);
            char *buf = femboy_malloc((size_t)s->length + 1);
            for (int i = 0; i < s->length; i++) {
                unsigned char c = (unsigned char)s->chars[i];

                buf[i] = (char)(id == BUILTIN_TO_UPPER ? toupper(c) : tolower(c));
            }
            buf[s->length] = '\0';
            *out = value_str_take(vm, buf, s->length);
            return FEMBOY_OK;
        }

        case BUILTIN_TRIM: {
            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            ObjString *s = AS_STRING(args[0]);
            int start = 0, end = s->length;
            while (start < end && isspace((unsigned char)s->chars[start])) start++;
            while (end > start && isspace((unsigned char)s->chars[end - 1])) end--;
            *out = value_str_n(vm, s->chars + start, end - start);
            return FEMBOY_OK;
        }

        case BUILTIN_CHAR_AT: {

            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            if (args[1].type != V_NUM) {
                femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                                 "charAt() expects a numeric index as the second argument");
                return FEMBOY_ERR_RUNTIME;
            }
            ObjString *s = AS_STRING(args[0]);
            if (!isfinite(args[1].as.num) || args[1].as.num < INT_MIN || args[1].as.num > INT_MAX)
                return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1, "charAt index out of range");
            int i = (int)args[1].as.num;
            if (i < 0 || i >= s->length) {
                *out = value_str(vm, "");
            } else {
                *out = value_str_n(vm, s->chars + i, 1);
            }
            return FEMBOY_OK;
        }

        case BUILTIN_REPLACE: {

            if (!require_string_arg(id, args, 0, 1, err, line)) return FEMBOY_ERR_RUNTIME;
            if (!require_string_arg(id, args, 1, 2, err, line)) return FEMBOY_ERR_RUNTIME;
            if (!require_string_arg(id, args, 2, 3, err, line)) return FEMBOY_ERR_RUNTIME;
            ObjString *s = AS_STRING(args[0]);
            ObjString *oldS = AS_STRING(args[1]);
            ObjString *newS = AS_STRING(args[2]);

            if (oldS->length == 0) {
                *out = value_str_n(vm, s->chars, s->length);
                return FEMBOY_OK;
            }

            int matches = 0;
            for (int i = 0; i <= s->length - oldS->length; ) {
                if (memcmp(s->chars + i, oldS->chars, (size_t)oldS->length) == 0) {
                    matches++;
                    i += oldS->length;
                } else {
                    i++;
                }
            }

            long new_total_len = (long)s->length + (long)matches * ((long)newS->length - (long)oldS->length);
            if (new_total_len < 0) new_total_len = 0;
            char *buf = femboy_malloc((size_t)new_total_len + 1);
            int w = 0;
            for (int i = 0; i < s->length; ) {
                if (i <= s->length - oldS->length && memcmp(s->chars + i, oldS->chars, (size_t)oldS->length) == 0) {
                    memcpy(buf + w, newS->chars, (size_t)newS->length);
                    w += newS->length;
                    i += oldS->length;
                } else {
                    buf[w++] = s->chars[i++];
                }
            }
            buf[w] = '\0';
            *out = value_str_take(vm, buf, w);
            return FEMBOY_OK;
        }

        case BUILTIN_SPLIT:

            return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                                    "split() must be called through the protected path, not through builtin_call "
                                    "(internal compiler error)");

        case BUILTIN_COUNT:
            break;
    }

    return femboy_error_set(err, FEMBOY_ERR_RUNTIME, line, -1,
                            "built-in function '%s' is not implemented (internal error)", builtin_name(id));
}