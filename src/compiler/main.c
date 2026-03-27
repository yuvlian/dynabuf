#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "definitions.h"

// ------ lexer

typedef enum {
    TOK_EOF, TOK_IDENTIFIER, TOK_NUMBER, TOK_STRING,
    TOK_LBRACE, TOK_RBRACE, TOK_LBRACKET, TOK_RBRACKET,
    TOK_SEMI, TOK_EQ, TOK_SYNTAX, TOK_PACKAGE, TOK_MESSAGE,
    TOK_ENUM, TOK_REPEATED, TOK_RESERVED, TOK_MAP,
    TOK_LANGLE, TOK_RANGLE, TOK_COMMA
} TokenType;

typedef struct {
    const char* src;
    size_t pos;
    size_t len;
    char current_token_text[MAX_NAME];
    int current_token_int;
} Lexer;

void lexer_init(Lexer* lex, const char* src) {
    lex->src = src;
    lex->pos = 0;
    lex->len = strlen(src);
}

char peek(Lexer* lex) {
    if (lex->pos >= lex->len) return 0;
    return lex->src[lex->pos];
}

char advance(Lexer* lex) {
    if (lex->pos >= lex->len) return 0;
    return lex->src[lex->pos++];
}

void skip_whitespace(Lexer* lex) {
    while (1) {
        char c = peek(lex);
        if (isspace(c)) {
            advance(lex);
        } else if (c == '/') {
            if (lex->pos + 1 < lex->len && lex->src[lex->pos + 1] == '/') {
                while (peek(lex) != '\n' && peek(lex) != 0) advance(lex);
            } else {
                break;
            }
        } else {
            break;
        }
    }
}

TokenType next_token(Lexer* lex) {
    skip_whitespace(lex);
    char c = peek(lex);
    if (c == 0) return TOK_EOF;

    if (isalpha(c) || c == '_') {
        int i = 0;
        while (isalnum(peek(lex)) || peek(lex) == '_') {
            if (i < MAX_NAME - 1) lex->current_token_text[i++] = advance(lex);
            else advance(lex);
        }
        lex->current_token_text[i] = 0;
        if (strcmp(lex->current_token_text, "syntax") == 0) return TOK_SYNTAX;
        if (strcmp(lex->current_token_text, "package") == 0) return TOK_PACKAGE;
        if (strcmp(lex->current_token_text, "message") == 0) return TOK_MESSAGE;
        if (strcmp(lex->current_token_text, "enum") == 0) return TOK_ENUM;
        if (strcmp(lex->current_token_text, "repeated") == 0) return TOK_REPEATED;
        if (strcmp(lex->current_token_text, "reserved") == 0) return TOK_RESERVED;
        if (strcmp(lex->current_token_text, "map") == 0) return TOK_MAP;
        return TOK_IDENTIFIER;
    }

    if (isdigit(c) || c == '-') { // naive
        int i = 0;
        lex->current_token_text[i++] = advance(lex);
        while (isdigit(peek(lex)) || peek(lex) == 'x' || (peek(lex) >= 'a' && peek(lex) <= 'f')) {
             if (i < MAX_NAME - 1) lex->current_token_text[i++] = advance(lex);
             else advance(lex);
        }
        lex->current_token_text[i] = 0;
        lex->current_token_int = (int)strtoll(lex->current_token_text, NULL, 0);
        return TOK_NUMBER;
    }

    if (c == '"') {
        advance(lex);
        int i = 0;
        while (peek(lex) != '"' && peek(lex) != 0) {
             if (i < MAX_NAME - 1) lex->current_token_text[i++] = advance(lex);
             else advance(lex);
        }
        lex->current_token_text[i] = 0;
        if (peek(lex) == '"') advance(lex);
        return TOK_STRING;
    }

    advance(lex);
    switch (c) {
        case '{': return TOK_LBRACE;
        case '}': return TOK_RBRACE;
        case ';': return TOK_SEMI;
        case '=': return TOK_EQ;
        case '[': return TOK_LBRACKET;
        case ']': return TOK_RBRACKET;
        case '<': return TOK_LANGLE;
        case '>': return TOK_RANGLE;
        case ',': return TOK_COMMA;
    }
    
    return TOK_EOF;
}

// ------ parser

FieldType parse_type(const char* type_str) {
    if (strcmp(type_str, "double") == 0) return TYPE_DOUBLE;
    if (strcmp(type_str, "float") == 0) return TYPE_FLOAT;
    if (strcmp(type_str, "int32") == 0) return TYPE_INT32;
    if (strcmp(type_str, "int64") == 0) return TYPE_INT64;
    if (strcmp(type_str, "uint32") == 0) return TYPE_UINT32;
    if (strcmp(type_str, "uint64") == 0) return TYPE_UINT64;
    if (strcmp(type_str, "sint32") == 0) return TYPE_SINT32;
    if (strcmp(type_str, "sint64") == 0) return TYPE_SINT64;
    if (strcmp(type_str, "fixed32") == 0) return TYPE_FIXED32;
    if (strcmp(type_str, "fixed64") == 0) return TYPE_FIXED64;
    if (strcmp(type_str, "sfixed32") == 0) return TYPE_SFIXED32;
    if (strcmp(type_str, "sfixed64") == 0) return TYPE_SFIXED64;
    if (strcmp(type_str, "bool") == 0) return TYPE_BOOL;
    if (strcmp(type_str, "string") == 0) return TYPE_STRING;
    if (strcmp(type_str, "bytes") == 0) return TYPE_BYTES;
    return TYPE_MESSAGE; // assume message or enum
}

void parse_proto(Lexer* lex, ProtoDefinition* def) {
    TokenType t;
    while ((t = next_token(lex)) != TOK_EOF) {
        if (t == TOK_SYNTAX) {
            next_token(lex); next_token(lex); next_token(lex);
        } else if (t == TOK_PACKAGE) {
            next_token(lex);
            strcpy(def->package, lex->current_token_text);
            next_token(lex);
        } else if (t == TOK_MESSAGE) {
            next_token(lex);
            Message* msg = &def->messages[def->message_count++];
            strcpy(msg->name, lex->current_token_text);
            msg->field_count = 0;
            next_token(lex);
            
            while ((t = next_token(lex)) != TOK_RBRACE) {
                if (t == TOK_RESERVED) {
                    while (next_token(lex) != TOK_SEMI);
                    continue;
                }
                
                Field* f = &msg->fields[msg->field_count++];
                f->repeated = false;
                
                if (t == TOK_REPEATED) {
                    f->repeated = true;
                    t = next_token(lex);
                } 
                
                if (t == TOK_MAP) {
                    f->repeated = true;
                    f->type = TYPE_MESSAGE;
                    
                    next_token(lex); // <
                    next_token(lex); // key_type
                    char key_type[MAX_NAME];
                    strcpy(key_type, lex->current_token_text);
                    
                    next_token(lex); // ,
                    next_token(lex); // value_type
                    char value_type[MAX_NAME];
                    strcpy(value_type, lex->current_token_text);
                    
                    next_token(lex); // >
                    next_token(lex); // field_name
                    strcpy(f->name, lex->current_token_text);
                    
                    // Synthetic MapEntry message
                    Message* entry = &def->messages[def->message_count++];
                    snprintf(entry->name, MAX_NAME, "%s_%s_Entry", msg->name, f->name);
                    strcpy(f->type_name, entry->name);
                    
                    // f1: key
                    Field* kf = &entry->fields[entry->field_count++];
                    kf->repeated = false;
                    kf->number = 1;
                    strcpy(kf->name, "key");
                    kf->type = parse_type(key_type);
                    if (kf->type == TYPE_MESSAGE) strcpy(kf->type_name, key_type);
                    
                    // f2: value
                    Field* vf = &entry->fields[entry->field_count++];
                    vf->repeated = false;
                    vf->number = 2;
                    strcpy(vf->name, "value");
                    vf->type = parse_type(value_type);
                    if (vf->type == TYPE_MESSAGE) strcpy(vf->type_name, value_type);
                } else {
                    char type_name[MAX_NAME];
                    strcpy(type_name, lex->current_token_text);
                    f->type = parse_type(type_name);
                    if (f->type == TYPE_MESSAGE) {
                       strcpy(f->type_name, type_name);
                    }
                    
                    next_token(lex); // field_name
                    strcpy(f->name, lex->current_token_text);
                }
                
                next_token(lex); // =
                next_token(lex); // field_num
                f->number = lex->current_token_int;
                
                TokenType next = next_token(lex); 
                if (next == TOK_LBRACKET) {
                     while (next_token(lex) != TOK_RBRACKET);
                     next_token(lex); 
                }
            }
        } else if (t == TOK_ENUM) {
            next_token(lex); 
            Enum* en = &def->enums[def->enum_count++];
            strcpy(en->name, lex->current_token_text);
            en->value_count = 0;
            next_token(lex); 
            
            while ((t = next_token(lex)) != TOK_RBRACE) {
                EnumValue* val = &en->values[en->value_count++];
                strcpy(val->name, lex->current_token_text);
                next_token(lex); 
                next_token(lex); 
                val->value = lex->current_token_int;
                next_token(lex); 
            }
        }
    }
}

// ------ c codegen

const char* c_type_map(FieldType type) {
    switch(type) {
        case TYPE_DOUBLE: return "double";
        case TYPE_FLOAT: return "float";
        case TYPE_INT64: return "int64_t";
        case TYPE_UINT64: return "uint64_t";
        case TYPE_INT32: return "int32_t";
        case TYPE_FIXED64: return "uint64_t";
        case TYPE_FIXED32: return "uint32_t";
        case TYPE_BOOL: return "bool";
        case TYPE_STRING: return "char*"; 
        case TYPE_BYTES: return "dynabuf_str"; 
        case TYPE_UINT32: return "uint32_t";
        case TYPE_SFIXED32: return "int32_t";
        case TYPE_SFIXED64: return "int64_t";
        case TYPE_SINT32: return "int32_t";
        case TYPE_SINT64: return "int64_t";
        default: return "void*";
    }
}

#define DYNABUF_WIRE_VARINT 0
#define DYNABUF_WIRE_I64    1
#define DYNABUF_WIRE_LEN    2
#define DYNABUF_WIRE_I32    5

int get_wire_type(FieldType type) {
    switch(type) {
        case TYPE_DOUBLE: return DYNABUF_WIRE_I64;
        case TYPE_FLOAT: return DYNABUF_WIRE_I32;
        case TYPE_INT64: case TYPE_UINT64: case TYPE_INT32: case TYPE_UINT32: 
        case TYPE_SINT32: case TYPE_SINT64: case TYPE_BOOL: case TYPE_ENUM:
            return DYNABUF_WIRE_VARINT;
        case TYPE_FIXED64: case TYPE_SFIXED64: return DYNABUF_WIRE_I64;
        case TYPE_FIXED32: case TYPE_SFIXED32: return DYNABUF_WIRE_I32;
        case TYPE_STRING: case TYPE_BYTES: case TYPE_MESSAGE:
            return DYNABUF_WIRE_LEN;
    }
    return DYNABUF_WIRE_VARINT;
}

bool is_scalar(FieldType type) {
    return type != TYPE_STRING && type != TYPE_BYTES && type != TYPE_MESSAGE;
}

void generate_c_header(FILE* f, ProtoDefinition* def, const char* out_base) {
    fprintf(f, "#ifndef %s_H\n#define %s_H\n\n", out_base, out_base);
    fprintf(f, "#include <stddef.h>\n");
    fprintf(f, "#include <string.h>\n");
    fprintf(f, "#include <stdbool.h>\n");
    fprintf(f, "#include <stdint.h>\n\n");
    
    fprintf(f, "#ifdef _WIN32\n#define EXPORT __declspec(dllexport)\n#else\n#define EXPORT\n#endif\n\n");
    fprintf(f, DYNABUF_H_INLINE);
    // enums
    for (int i = 0; i < def->enum_count; i++) {
        fprintf(f, "typedef enum { \n");
        for (int j = 0; j < def->enums[i].value_count; j++) {
            fprintf(f, "    %s_%s = %d,\n", def->enums[i].name, def->enums[i].values[j].name, def->enums[i].values[j].value);
        }
        fprintf(f, "} %s;\n\n", def->enums[i].name);
    }
    
    // struct decls
    for (int i = 0; i < def->message_count; i++) {
        fprintf(f, "typedef struct %s %s;\n", def->messages[i].name, def->messages[i].name);
    }
    fprintf(f, "\n");


    // struct impls
    for (int i = 0; i < def->message_count; i++) {
        fprintf(f, "struct %s {\n", def->messages[i].name);
        for (int j = 0; j < def->messages[i].field_count; j++) {
            Field* fd = &def->messages[i].fields[j];
            if (fd->repeated) {
                if (fd->type == TYPE_MESSAGE) {
                    fprintf(f, "    %s* %s;\n", fd->type_name, fd->name);
                    fprintf(f, "    size_t %s_count;\n", fd->name);
                } else if (fd->type == TYPE_ENUM) {
                     fprintf(f, "    %s* %s;\n", fd->type_name, fd->name);
                     fprintf(f, "    size_t %s_count;\n", fd->name);
                } else {
                    fprintf(f, "    %s* %s;\n", c_type_map(fd->type), fd->name);
                    fprintf(f, "    size_t %s_count;\n", fd->name);
                }
            } else {
                 if (fd->type == TYPE_MESSAGE) {
                    fprintf(f, "    %s* %s;\n", fd->type_name, fd->name);
                } else if (fd->type == TYPE_ENUM) {
                     fprintf(f, "    %s %s;\n", fd->type_name, fd->name);
                } else {
                    fprintf(f, "    %s %s;\n", c_type_map(fd->type), fd->name);
                }
            }
        }
        fprintf(f, "};\n\n");
        fprintf(f, "EXPORT void %s_init(%s* msg);\n", def->messages[i].name, def->messages[i].name);
        fprintf(f, "EXPORT void %s_free(%s* msg);\n", def->messages[i].name, def->messages[i].name);
        fprintf(f, "EXPORT size_t %s_calc_size(%s* msg);\n", def->messages[i].name, def->messages[i].name);
        fprintf(f, "EXPORT bool %s_encode(%s* msg, dynabuf_writer* w);\n", def->messages[i].name, def->messages[i].name);
        fprintf(f, "EXPORT bool %s_decode(%s* msg, dynabuf_reader* r);\n\n", def->messages[i].name, def->messages[i].name);
    }

    fprintf(f, "#endif\n");
}

void generate_c_source(FILE* f, ProtoDefinition* def, const char* header_name) {
    fprintf(f, "#include \"%s.h\"\n", header_name);
    fprintf(f, "#include <stdlib.h>\n");
    fprintf(f, "#include <string.h>\n\n");

    fprintf(f, "static void* dynabuf_realloc_array(void* ptr, size_t count, size_t size) {\n");
    fprintf(f, "    return realloc(ptr, count * size);\n");
    fprintf(f, "}\n\n");

    for (int i = 0; i < def->message_count; i++) {
        Message* m = &def->messages[i];

        fprintf(f, "void %s_init(%s* msg) {\n", m->name, m->name);
        fprintf(f, "    memset(msg, 0, sizeof(%s));\n", m->name);
        fprintf(f, "}\n\n");

        fprintf(f, "void %s_free(%s* msg) {\n", m->name, m->name);
        for(int j=0; j<m->field_count; j++) {
             Field* fd = &m->fields[j];
             if (fd->repeated) {
                 if (fd->type == TYPE_MESSAGE) {
                     fprintf(f, "    for(size_t i=0; i<msg->%s_count; i++) %s_free(&msg->%s[i]);\n", fd->name, fd->type_name, fd->name);
                 }
                 if (fd->type == TYPE_STRING || fd->type == TYPE_BYTES) {
                      fprintf(f, "    for(size_t i=0; i<msg->%s_count; i++) if(msg->%s[i]) free(msg->%s[i]);\n", fd->name, fd->name, fd->name);
                 }
                 fprintf(f, "    if(msg->%s) free(msg->%s);\n", fd->name, fd->name);
             } else {
                 if (fd->type == TYPE_MESSAGE) {
                     fprintf(f, "    if(msg->%s) { %s_free(msg->%s); free(msg->%s); }\n", fd->name, fd->type_name, fd->name, fd->name);
                 } else if (fd->type == TYPE_STRING) {
                     fprintf(f, "    if(msg->%s) free(msg->%s);\n", fd->name, fd->name);
                 } else if (fd->type == TYPE_BYTES) {
                     fprintf(f, "    if(msg->%s.data && msg->%s.own_data) free(msg->%s.data);\n", fd->name, fd->name, fd->name);
                 }
             }
        }
        fprintf(f, "}\n\n");

        fprintf(f, "size_t %s_calc_size(%s* msg) {\n", m->name, m->name);
        fprintf(f, "    size_t total = 0;\n");
        for(int j=0; j<m->field_count; j++) {
            Field* fd = &m->fields[j];
            int wire = get_wire_type(fd->type);
            
            if (fd->repeated) {
                if (is_scalar(fd->type)) {
                    fprintf(f, "    if (msg->%s_count > 0) {\n", fd->name);
                    fprintf(f, "        size_t packed_size = 0;\n");
                    fprintf(f, "        for(size_t i=0; i<msg->%s_count; i++) {\n", fd->name);
                    if (wire == DYNABUF_WIRE_VARINT) {
                        if (fd->type == TYPE_SINT32) fprintf(f, "            packed_size += dynabuf_varint_size(dynabuf_zigzag32(msg->%s[i]));\n", fd->name);
                        else if (fd->type == TYPE_SINT64) fprintf(f, "            packed_size += dynabuf_varint_size(dynabuf_zigzag64(msg->%s[i]));\n", fd->name);
                        else fprintf(f, "            packed_size += dynabuf_varint_size((uint64_t)msg->%s[i]);\n", fd->name);
                    } else if (wire == DYNABUF_WIRE_I64) {
                        fprintf(f, "            packed_size += 8;\n");
                    } else if (wire == DYNABUF_WIRE_I32) {
                        fprintf(f, "            packed_size += 4;\n");
                    }
                    fprintf(f, "        }\n");
                    fprintf(f, "        total += dynabuf_tag_size(%d) + dynabuf_varint_size(packed_size) + packed_size;\n", fd->number);
                    fprintf(f, "    }\n");
                } else {
                     fprintf(f, "    for(size_t i=0; i<msg->%s_count; i++) {\n", fd->name);
                     fprintf(f, "        total += dynabuf_tag_size(%d);\n", fd->number);
                     if (fd->type == TYPE_MESSAGE) {
                         fprintf(f, "        size_t msg_size = %s_calc_size(&msg->%s[i]);\n", fd->type_name, fd->name);
                         fprintf(f, "        total += dynabuf_varint_size(msg_size) + msg_size;\n");
                     } else if (fd->type == TYPE_STRING) {
                         fprintf(f, "        size_t len = strlen(msg->%s[i]);\n", fd->name);
                         fprintf(f, "        total += dynabuf_varint_size(len) + len;\n");
                     } else if (fd->type == TYPE_BYTES) {
                         fprintf(f, "        total += dynabuf_varint_size(msg->%s[i].size) + msg->%s[i].size;\n", fd->name, fd->name);
                     }
                     fprintf(f, "    }\n");
                }
            } else {
                fprintf(f, "    if (");
                if(fd->type == TYPE_MESSAGE) fprintf(f, "msg->%s != NULL", fd->name); 
                else if (fd->type == TYPE_STRING) fprintf(f, "msg->%s != NULL && msg->%s[0] != '\\0'", fd->name, fd->name);
                else if (fd->type == TYPE_BYTES) fprintf(f, "msg->%s.size > 0", fd->name);
                else fprintf(f, "msg->%s != 0", fd->name);
                fprintf(f, ") {\n");

                fprintf(f, "        total += dynabuf_tag_size(%d);\n", fd->number);
                if (fd->type == TYPE_MESSAGE) {
                     fprintf(f, "        size_t msg_size = %s_calc_size(msg->%s);\n", fd->type_name, fd->name);
                     fprintf(f, "        total += dynabuf_varint_size(msg_size) + msg_size;\n");
                } else if (wire == DYNABUF_WIRE_VARINT) {
                     if (fd->type == TYPE_SINT32) fprintf(f, "        total += dynabuf_varint_size(dynabuf_zigzag32(msg->%s));\n", fd->name);
                     else if (fd->type == TYPE_SINT64) fprintf(f, "        total += dynabuf_varint_size(dynabuf_zigzag64(msg->%s));\n", fd->name);
                     else fprintf(f, "        total += dynabuf_varint_size((uint64_t)msg->%s);\n", fd->name);
                } else if (wire == DYNABUF_WIRE_I64) {
                     fprintf(f, "        total += 8;\n");
                } else if (wire == DYNABUF_WIRE_I32) {
                     fprintf(f, "        total += 4;\n");
                } else if (fd->type == TYPE_STRING) {
                     fprintf(f, "        size_t len = strlen(msg->%s);\n", fd->name);
                     fprintf(f, "        total += dynabuf_varint_size(len) + len;\n");
                } else if (fd->type == TYPE_BYTES) {
                     fprintf(f, "        total += dynabuf_varint_size(msg->%s.size) + msg->%s.size;\n", fd->name, fd->name);
                }
                fprintf(f, "    }\n");
            }
        }
        fprintf(f, "    return total;\n");
        fprintf(f, "}\n\n");

        fprintf(f, "bool %s_encode(%s* msg, dynabuf_writer* w) {\n", m->name, m->name);
        for(int j=0; j<m->field_count; j++) {
             Field* fd = &m->fields[j];
             int wire = get_wire_type(fd->type);
             
             if (fd->repeated) {
                 if (is_scalar(fd->type)) {
                     fprintf(f, "    if (msg->%s_count > 0) {\n", fd->name);
                     fprintf(f, "        dynabuf_write_tag(w, %d, DYNABUF_WIRE_LEN);\n", fd->number);
                     fprintf(f, "        size_t packed_size = 0;\n");
                     fprintf(f, "        for(size_t i=0; i<msg->%s_count; i++) {\n", fd->name);
                      if (wire == DYNABUF_WIRE_VARINT) {
                        if (fd->type == TYPE_SINT32) fprintf(f, "            packed_size += dynabuf_varint_size(dynabuf_zigzag32(msg->%s[i]));\n", fd->name);
                        else if (fd->type == TYPE_SINT64) fprintf(f, "            packed_size += dynabuf_varint_size(dynabuf_zigzag64(msg->%s[i]));\n", fd->name);
                        else fprintf(f, "            packed_size += dynabuf_varint_size((uint64_t)msg->%s[i]);\n", fd->name);
                    } else if (wire == DYNABUF_WIRE_I64) {
                        fprintf(f, "            packed_size += 8;\n");
                    } else if (wire == DYNABUF_WIRE_I32) {
                        fprintf(f, "            packed_size += 4;\n");
                    }
                     fprintf(f, "        }\n");
                     fprintf(f, "        dynabuf_write_varint(w, packed_size);\n");
                     fprintf(f, "        for(size_t i=0; i<msg->%s_count; i++) {\n", fd->name);
                     if (wire == DYNABUF_WIRE_VARINT) {
                         if (fd->type == TYPE_SINT32) fprintf(f, "             dynabuf_write_varint(w, dynabuf_zigzag32(msg->%s[i]));\n", fd->name);
                         else if (fd->type == TYPE_SINT64) fprintf(f, "             dynabuf_write_varint(w, dynabuf_zigzag64(msg->%s[i]));\n", fd->name);
                         else fprintf(f, "             dynabuf_write_varint(w, (uint64_t)msg->%s[i]);\n", fd->name);
                     } else if (wire == DYNABUF_WIRE_I64) {
                         fprintf(f, "             dynabuf_write_fixed64(w, *(uint64_t*)&msg->%s[i]);\n", fd->name);
                     } else if (wire == DYNABUF_WIRE_I32) {
                         fprintf(f, "             dynabuf_write_fixed32(w, *(uint32_t*)&msg->%s[i]);\n", fd->name);
                     }
                     fprintf(f, "        }\n");
                     fprintf(f, "    }\n");
                 } else {
                     fprintf(f, "    for(size_t i=0; i<msg->%s_count; i++) {\n", fd->name);
                     if (fd->type == TYPE_MESSAGE) {
                         fprintf(f, "        dynabuf_write_tag(w, %d, DYNABUF_WIRE_LEN);\n", fd->number);
                         fprintf(f, "        size_t s = %s_calc_size(&msg->%s[i]);\n", fd->type_name, fd->name);
                         fprintf(f, "        dynabuf_write_varint(w, s);\n");
                         fprintf(f, "        %s_encode(&msg->%s[i], w);\n", fd->type_name, fd->name);
                     } else if (fd->type == TYPE_STRING) {
                         fprintf(f, "        dynabuf_write_tag(w, %d, DYNABUF_WIRE_LEN);\n", fd->number);
                         fprintf(f, "        size_t len = strlen(msg->%s[i]);\n", fd->name);
                         fprintf(f, "        dynabuf_write_varint(w, len);\n");
                         fprintf(f, "        dynabuf_write_bytes(w, (uint8_t*)msg->%s[i], len);\n", fd->name);
                     }
                     fprintf(f, "    }\n");
                 }
             } else {
                fprintf(f, "    if (");
                if(fd->type == TYPE_MESSAGE) fprintf(f, "msg->%s != NULL", fd->name); 
                else if (fd->type == TYPE_STRING) fprintf(f, "msg->%s != NULL && msg->%s[0] != '\\0'", fd->name, fd->name);
                else if (fd->type == TYPE_BYTES) fprintf(f, "msg->%s.size > 0", fd->name);
                else fprintf(f, "msg->%s != 0", fd->name);
                fprintf(f, ") {\n");

                if (fd->type == TYPE_MESSAGE) {
                    fprintf(f, "        dynabuf_write_tag(w, %d, DYNABUF_WIRE_LEN);\n", fd->number);
                    fprintf(f, "        size_t s = %s_calc_size(msg->%s);\n", fd->type_name, fd->name);
                    fprintf(f, "        dynabuf_write_varint(w, s);\n");
                    fprintf(f, "        %s_encode(msg->%s, w);\n", fd->type_name, fd->name);
                } else if (wire == DYNABUF_WIRE_LEN) {
                    fprintf(f, "        dynabuf_write_tag(w, %d, DYNABUF_WIRE_LEN);\n", fd->number);
                    if (fd->type == TYPE_STRING) {
                        fprintf(f, "        size_t len = strlen(msg->%s);\n", fd->name);
                        fprintf(f, "        dynabuf_write_varint(w, len);\n");
                        fprintf(f, "        dynabuf_write_bytes(w, (uint8_t*)msg->%s, len);\n", fd->name);
                    } else if (fd->type == TYPE_BYTES) {
                        fprintf(f, "        dynabuf_write_varint(w, msg->%s.size);\n", fd->name);
                        fprintf(f, "        dynabuf_write_bytes(w, msg->%s.data, msg->%s.size);\n", fd->name, fd->name);
                    }
                } else {
                     int wt = (wire == DYNABUF_WIRE_I32) ? DYNABUF_WIRE_I32 : (wire == DYNABUF_WIRE_I64 ? DYNABUF_WIRE_I64 : DYNABUF_WIRE_VARINT);
                     fprintf(f, "        dynabuf_write_tag(w, %d, %d);\n", fd->number, wt);
                     if (wire == DYNABUF_WIRE_VARINT) {
                         if (fd->type == TYPE_SINT32) fprintf(f, "        dynabuf_write_varint(w, dynabuf_zigzag32(msg->%s));\n", fd->name);
                         else if (fd->type == TYPE_SINT64) fprintf(f, "        dynabuf_write_varint(w, dynabuf_zigzag64(msg->%s));\n", fd->name);
                         else fprintf(f, "        dynabuf_write_varint(w, (uint64_t)msg->%s);\n", fd->name);
                     } else if (wire == DYNABUF_WIRE_I64) {
                         fprintf(f, "        dynabuf_write_fixed64(w, *(uint64_t*)&msg->%s);\n", fd->name);
                     } else if (wire == DYNABUF_WIRE_I32) {
                         fprintf(f, "        dynabuf_write_fixed32(w, *(uint32_t*)&msg->%s);\n", fd->name);
                     }
                }
                fprintf(f, "    }\n");
             }
        }
        fprintf(f, "    return !w->failed;\n");
        fprintf(f, "}\n\n");

        fprintf(f, "bool %s_decode(%s* msg, dynabuf_reader* r) {\n", m->name, m->name);
        fprintf(f, "    uint32_t tag_field; uint8_t tag_wire;\n");
        fprintf(f, "    while(dynabuf_read_tag(r, &tag_field, &tag_wire)) {\n");
        fprintf(f, "        switch(tag_field) {\n");
        for(int j=0; j<m->field_count; j++) {
             Field* fd = &m->fields[j];
             int wire = get_wire_type(fd->type);
             fprintf(f, "            case %d: {\n", fd->number);
             
             if (fd->repeated) {
                 if (is_scalar(fd->type)) {
                     fprintf(f, "                if (tag_wire == DYNABUF_WIRE_LEN) {\n");
                     fprintf(f, "                    uint64_t len_val; dynabuf_read_varint(r, &len_val);\n");
                     fprintf(f, "                    size_t end = r->pos + len_val;\n");
                     fprintf(f, "                    while (r->pos < end) {\n");
                     fprintf(f, "                        msg->%s = dynabuf_realloc_array(msg->%s, msg->%s_count + 1, sizeof(%s));\n", fd->name, fd->name, fd->name, c_type_map(fd->type));
                     if (wire == DYNABUF_WIRE_VARINT) {
                         fprintf(f, "                        uint64_t v; dynabuf_read_varint(r, &v);\n");
                         if (fd->type == TYPE_SINT32) fprintf(f, "                        msg->%s[msg->%s_count++] = dynabuf_unzigzag32((uint32_t)v);\n", fd->name, fd->name);
                         else if (fd->type == TYPE_SINT64) fprintf(f, "                        msg->%s[msg->%s_count++] = dynabuf_unzigzag64(v);\n", fd->name, fd->name);
                         else fprintf(f, "                        msg->%s[msg->%s_count++] = (%s)v;\n", fd->name, fd->name, (fd->type == TYPE_ENUM) ? fd->type_name : c_type_map(fd->type));
                     } else if (wire == DYNABUF_WIRE_I64) {
                         fprintf(f, "                        uint64_t v; dynabuf_read_fixed64(r, &v);\n");
                         fprintf(f, "                        msg->%s[msg->%s_count++] = *(%s*)&v;\n", fd->name, fd->name, c_type_map(fd->type));
                     } else if (wire == DYNABUF_WIRE_I32) {
                         fprintf(f, "                        uint32_t v; dynabuf_read_fixed32(r, &v);\n");
                         fprintf(f, "                        msg->%s[msg->%s_count++] = *(%s*)&v;\n", fd->name, fd->name, c_type_map(fd->type));
                     }
                     fprintf(f, "                    }\n");
                     fprintf(f, "                } else {\n");
                     fprintf(f, "                     // Non-packed repeated primitive\n");
                         fprintf(f, "                     msg->%s = dynabuf_realloc_array(msg->%s, msg->%s_count + 1, sizeof(%s));\n", fd->name, fd->name, fd->name, (fd->type == TYPE_ENUM) ? fd->type_name : c_type_map(fd->type));
                         if (wire == DYNABUF_WIRE_VARINT) {
                             fprintf(f, "                     uint64_t v; dynabuf_read_varint(r, &v);\n");
                             if (fd->type == TYPE_SINT32) fprintf(f, "                     msg->%s[msg->%s_count++] = dynabuf_unzigzag32((uint32_t)v);\n", fd->name, fd->name);
                             else if (fd->type == TYPE_SINT64) fprintf(f, "                     msg->%s[msg->%s_count++] = dynabuf_unzigzag64(v);\n", fd->name, fd->name);
                             else fprintf(f, "                     msg->%s[msg->%s_count++] = (%s)v;\n", fd->name, fd->name, (fd->type == TYPE_ENUM) ? fd->type_name : c_type_map(fd->type));
                         } else if (wire == DYNABUF_WIRE_I64) {
                             fprintf(f, "                     uint64_t v; dynabuf_read_fixed64(r, &v);\n");
                             fprintf(f, "                     msg->%s[msg->%s_count++] = *(%s*)&v;\n", fd->name, fd->name, c_type_map(fd->type));
                         } else if (wire == DYNABUF_WIRE_I32) {
                             fprintf(f, "                     uint32_t v; dynabuf_read_fixed32(r, &v);\n");
                             fprintf(f, "                     msg->%s[msg->%s_count++] = *(%s*)&v;\n", fd->name, fd->name, c_type_map(fd->type));
                         }
                     fprintf(f, "                }\n");
                 } else {
                     fprintf(f, "                msg->%s = dynabuf_realloc_array(msg->%s, msg->%s_count + 1, sizeof(%s));\n", fd->name, fd->name, fd->name, (fd->type == TYPE_MESSAGE) ? fd->type_name : c_type_map(fd->type));
                     if (fd->type == TYPE_MESSAGE) {
                         fprintf(f, "                %s_init(&msg->%s[msg->%s_count]);\n", fd->type_name, fd->name, fd->name);
                         fprintf(f, "                uint64_t len; dynabuf_read_varint(r, &len);\n");
                         fprintf(f, "                dynabuf_reader nested = { r->buf + r->pos, len, 0 };\n");
                         fprintf(f, "                %s_decode(&msg->%s[msg->%s_count], &nested);\n", fd->type_name, fd->name, fd->name);
                         fprintf(f, "                msg->%s_count++;\n", fd->name);
                         fprintf(f, "                r->pos += len;\n");
                     } else if (fd->type == TYPE_STRING) {
                         fprintf(f, "                uint64_t len; dynabuf_read_varint(r, &len);\n");
                         fprintf(f, "                char* str = malloc(len + 1);\n");
                         fprintf(f, "                memcpy(str, r->buf + r->pos, len); str[len] = 0;\n");
                         fprintf(f, "                msg->%s[msg->%s_count++] = str;\n", fd->name, fd->name);
                         fprintf(f, "                r->pos += len;\n");
                     }
                 }
             } else {
                 if (fd->type == TYPE_MESSAGE) {
                     fprintf(f, "                if (!msg->%s) { msg->%s = malloc(sizeof(%s)); %s_init(msg->%s); }\n", fd->name, fd->name, fd->type_name, fd->type_name, fd->name);
                     fprintf(f, "                uint64_t len; dynabuf_read_varint(r, &len);\n");
                     fprintf(f, "                dynabuf_reader nested = { r->buf + r->pos, len, 0 };\n");
                     fprintf(f, "                %s_decode(msg->%s, &nested);\n", fd->type_name, fd->name);
                     fprintf(f, "                r->pos += len;\n");
                 } else if (fd->type == TYPE_STRING) {
                     fprintf(f, "                uint64_t len; dynabuf_read_varint(r, &len);\n");
                     fprintf(f, "                if (msg->%s) free(msg->%s);\n", fd->name, fd->name);
                     fprintf(f, "                msg->%s = malloc(len + 1);\n", fd->name);
                     fprintf(f, "                memcpy(msg->%s, r->buf + r->pos, len); msg->%s[len] = 0;\n", fd->name, fd->name);
                     fprintf(f, "                r->pos += len;\n");
                 } else if (fd->type == TYPE_BYTES) {
                     fprintf(f, "                uint64_t len; dynabuf_read_varint(r, &len);\n");
                     fprintf(f, "                if (msg->%s.data && msg->%s.own_data) free(msg->%s.data);\n", fd->name, fd->name, fd->name);
                     fprintf(f, "                msg->%s.data = malloc(len);\n", fd->name);
                     fprintf(f, "                memcpy(msg->%s.data, r->buf + r->pos, len);\n", fd->name);
                     fprintf(f, "                msg->%s.size = len;\n", fd->name);
                     fprintf(f, "                msg->%s.own_data = true;\n", fd->name);
                     fprintf(f, "                r->pos += len;\n");
                 } else {
                     if (wire == DYNABUF_WIRE_VARINT) {
                         fprintf(f, "                uint64_t v; dynabuf_read_varint(r, &v);\n");
                         if (fd->type == TYPE_SINT32) fprintf(f, "                msg->%s = dynabuf_unzigzag32((uint32_t)v);\n", fd->name);
                         else if (fd->type == TYPE_SINT64) fprintf(f, "                msg->%s = dynabuf_unzigzag64(v);\n", fd->name);
                         else fprintf(f, "                msg->%s = (%s)v;\n", fd->name, (fd->type == TYPE_ENUM) ? fd->type_name : c_type_map(fd->type));
                     } else if (wire == DYNABUF_WIRE_I64) {
                         fprintf(f, "                uint64_t v; dynabuf_read_fixed64(r, &v);\n");
                         fprintf(f, "                msg->%s = *(%s*)&v;\n", fd->name, c_type_map(fd->type));
                     } else if (wire == DYNABUF_WIRE_I32) {
                         fprintf(f, "                uint32_t v; dynabuf_read_fixed32(r, &v);\n");
                         fprintf(f, "                msg->%s = *(%s*)&v;\n", fd->name, c_type_map(fd->type));
                     }
                 }
             }
             fprintf(f, "            } break;\n");
        }
        fprintf(f, "            default: {\n");
        fprintf(f, "                // Skip unknown field\n");
        fprintf(f, "                if (tag_wire == DYNABUF_WIRE_VARINT) { uint64_t v; dynabuf_read_varint(r, &v); }\n");
        fprintf(f, "                else if (tag_wire == DYNABUF_WIRE_I64) { r->pos += 8; }\n");
        fprintf(f, "                else if (tag_wire == DYNABUF_WIRE_I32) { r->pos += 4; }\n");
        fprintf(f, "                else if (tag_wire == DYNABUF_WIRE_LEN) { uint64_t v; dynabuf_read_varint(r, &v); r->pos += v; }\n");
        fprintf(f, "            } break;\n");
        fprintf(f, "        }\n");
        fprintf(f, "    }\n");
        fprintf(f, "    return true;\n");
        fprintf(f, "}\n\n");
    }
}

void generate_rust_bindings(FILE* f, ProtoDefinition* def) {
    fprintf(f, "// Generated by dynabuf::dynac.\n\n");
    fprintf(f, "#![allow(dead_code)]\n");
    fprintf(f, "#![allow(non_snake_case)]\n");
    fprintf(f, "#![allow(unused_imports)]\n\n");

    fprintf(f, "use std::ffi::{c_void, c_char, CStr};\n");
    fprintf(f, "use libloading::{Library, Symbol};\n\n");
    
    fprintf(f, "#[repr(C)]\n");
    fprintf(f, "#[derive(Debug, Copy, Clone)]\n");
    fprintf(f, "pub struct DynabufWriter {\n");
    fprintf(f, "    pub buf: *mut u8,\n");
    fprintf(f, "    pub len: usize,\n");
    fprintf(f, "    pub cap: usize,\n");
    fprintf(f, "    pub failed: bool,\n");
    fprintf(f, "}\n\n");

    fprintf(f, "#[repr(C)]\n");
    fprintf(f, "#[derive(Debug, Copy, Clone)]\n");
    fprintf(f, "pub struct DynabufReader {\n");
    fprintf(f, "    pub buf: *const u8,\n");
    fprintf(f, "    pub len: usize,\n");
    fprintf(f, "    pub pos: usize,\n");
    fprintf(f, "}\n\n");

    fprintf(f, "#[repr(C)]\n");
    fprintf(f, "#[derive(Debug, Copy, Clone)]\n");
    fprintf(f, "pub struct DynabufStr {\n");
    fprintf(f, "    pub data: *mut u8,\n");
    fprintf(f, "    pub size: usize,\n");
    fprintf(f, "    pub cap: usize,\n");
    fprintf(f, "    pub own_data: bool,\n");
    fprintf(f, "}\n\n");

    for (int i = 0; i < def->enum_count; i++) {
        fprintf(f, "#[repr(C)]\n");
        fprintf(f, "#[derive(Debug, Copy, Clone, PartialEq, Eq)]\n");
        fprintf(f, "pub enum %s {\n", def->enums[i].name);
        for (int j = 0; j < def->enums[i].value_count; j++) {
            fprintf(f, "    %s = %d,\n", def->enums[i].values[j].name, def->enums[i].values[j].value);
        }
        fprintf(f, "}\n\n");
    }

    for (int i = 0; i < def->message_count; i++) {
         Message* m = &def->messages[i];
         fprintf(f, "#[repr(C)]\n");
         fprintf(f, "#[derive(Debug, Copy, Clone)]\n");
         fprintf(f, "pub struct %s {\n", m->name);
         for(int j=0; j<m->field_count; j++) {
             Field* fd = &m->fields[j];
             const char* rust_type = "usize"; 
             if (fd->type == TYPE_INT32 || fd->type == TYPE_SINT32 || fd->type == TYPE_SFIXED32) rust_type = "i32";
             else if (fd->type == TYPE_INT64 || fd->type == TYPE_SINT64 || fd->type == TYPE_SFIXED64) rust_type = "i64";
             else if (fd->type == TYPE_UINT32 || fd->type == TYPE_FIXED32) rust_type = "u32";
             else if (fd->type == TYPE_UINT64 || fd->type == TYPE_FIXED64) rust_type = "u64";
             else if (fd->type == TYPE_FLOAT) rust_type = "f32";
             else if (fd->type == TYPE_DOUBLE) rust_type = "f64";
             else if (fd->type == TYPE_BOOL) rust_type = "bool";
             
             if (fd->repeated) {
                 if (fd->type == TYPE_MESSAGE) fprintf(f, "    pub %s: *mut %s,\n", fd->name, fd->type_name);
                 else if (fd->type == TYPE_ENUM) fprintf(f, "    pub %s: *mut %s,\n", fd->name, fd->type_name);
                 else if (fd->type == TYPE_STRING) fprintf(f, "    pub %s: *mut *mut c_char,\n", fd->name);
                 else if (fd->type == TYPE_BYTES) fprintf(f, "    pub %s: *mut DynabufStr,\n", fd->name);
                 else fprintf(f, "    pub %s: *mut %s,\n", fd->name, rust_type);
                 
                 fprintf(f, "    pub %s_count: usize,\n", fd->name);
             } else {
                 if (fd->type == TYPE_MESSAGE) fprintf(f, "    pub %s: *mut %s,\n", fd->name, fd->type_name);
                 else if (fd->type == TYPE_ENUM) fprintf(f, "    pub %s: %s,\n", fd->name, fd->type_name);
                 else if (fd->type == TYPE_STRING) fprintf(f, "    pub %s: *mut c_char,\n", fd->name);
                 else if (fd->type == TYPE_BYTES) fprintf(f, "    pub %s: DynabufStr,\n", fd->name);
                 else fprintf(f, "    pub %s: %s,\n", fd->name, rust_type);
             }
         }
         fprintf(f, "}\n\n");
    }


    fprintf(f, "pub struct ProtoLib {\n");
    fprintf(f, "    lib: Library,\n");
    fprintf(f, "}\n\n");
    
    fprintf(f, "impl ProtoLib {\n");
    fprintf(f, "    pub fn new(path: &str) -> std::result::Result<Self, libloading::Error> {\n");
    fprintf(f, "        let lib = unsafe { Library::new(path)? };\n");
    fprintf(f, "        Ok(Self { lib })\n");
    fprintf(f, "    }\n\n");

    for (int i = 0; i < def->message_count; i++) {
        Message* m = &def->messages[i];
        fprintf(f, "    pub fn %s_init(&self, msg: *mut %s) -> std::result::Result<(), libloading::Error> {\n", m->name, m->name);
        fprintf(f, "        let func: Symbol<unsafe extern \"C\" fn(*mut %s)> = unsafe { self.lib.get(b\"%s_init\")? };\n", m->name, m->name);
        fprintf(f, "        unsafe { func(msg) };\n");
        fprintf(f, "        Ok(())\n");
        fprintf(f, "    }\n");

        fprintf(f, "    pub fn %s_free(&self, msg: *mut %s) -> std::result::Result<(), libloading::Error> {\n", m->name, m->name);
        fprintf(f, "        let func: Symbol<unsafe extern \"C\" fn(*mut %s)> = unsafe { self.lib.get(b\"%s_free\")? };\n", m->name, m->name);
        fprintf(f, "        unsafe { func(msg) };\n");
        fprintf(f, "        Ok(())\n");
        fprintf(f, "    }\n");

        fprintf(f, "    pub fn %s_calc_size(&self, msg: *mut %s) -> std::result::Result<usize, libloading::Error> {\n", m->name, m->name);
        fprintf(f, "        let func: Symbol<unsafe extern \"C\" fn(*mut %s) -> usize> = unsafe { self.lib.get(b\"%s_calc_size\")? };\n", m->name, m->name);
        fprintf(f, "        Ok(unsafe { func(msg) })\n");
        fprintf(f, "    }\n");

        fprintf(f, "    pub fn %s_encode(&self, msg: *mut %s, w: *mut DynabufWriter) -> std::result::Result<bool, libloading::Error> {\n", m->name, m->name);
        fprintf(f, "        let func: Symbol<unsafe extern \"C\" fn(*mut %s, *mut DynabufWriter) -> bool> = unsafe { self.lib.get(b\"%s_encode\")? };\n", m->name, m->name);
        fprintf(f, "        Ok(unsafe { func(msg, w) })\n");
        fprintf(f, "    }\n");

        fprintf(f, "    pub fn %s_decode(&self, msg: *mut %s, r: *mut DynabufReader) -> std::result::Result<bool, libloading::Error> {\n", m->name, m->name);
        fprintf(f, "        let func: Symbol<unsafe extern \"C\" fn(*mut %s, *mut DynabufReader) -> bool> = unsafe { self.lib.get(b\"%s_decode\")? };\n", m->name, m->name);
        fprintf(f, "        Ok(unsafe { func(msg, r) })\n");
        fprintf(f, "    }\n\n");
    }
    fprintf(f, "}\n");
}

void resolve_types(ProtoDefinition* def) {
    for (int i = 0; i < def->message_count; i++) {
        Message* m = &def->messages[i];
        for (int j = 0; j < m->field_count; j++) {
            Field* f = &m->fields[j];
            if (f->type == TYPE_MESSAGE) {
                for (int k = 0; k < def->enum_count; k++) {
                    if (strcmp(f->type_name, def->enums[k].name) == 0) {
                        f->type = TYPE_ENUM;
                        break;
                    }
                }
            }
        }
    }
}

// ------ cli

typedef struct {
    const char* proto_file;
    const char* out_base;
    bool build;
    bool optimize;
} ToolConfig;

void print_usage(const char* exe) {
    printf("Usage: %s <proto_file> [options]\n", exe);
    printf("Options:\n");
    printf("  --name <base>     Base output name (default: output)\n");
    printf("  --build           Build shared library\n");
    printf("  --no-opt          Disable optimization flags\n");
}

bool parse_args(int argc, char** argv, ToolConfig* cfg) {
    if (argc < 2) return false;

    cfg->proto_file = argv[1];
    cfg->out_base   = "output";
    cfg->build      = false;
    cfg->optimize   = true;

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--build") == 0) {
            cfg->build = true;
        } else if (strcmp(argv[i], "--no-opt") == 0) {
            cfg->optimize = false;
        } else if (strcmp(argv[i], "--name") == 0 && i + 1 < argc) {
            cfg->out_base = argv[++i];
        } else {
            return false;
        }
    }
    return true;
}

char* load_file(const char* path, long* out_size) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* data = malloc(size + 1);
    fread(data, 1, size, f);
    data[size] = 0;

    fclose(f);
    if (out_size) *out_size = size;
    return data;
}

void generate_outputs(const ToolConfig* cfg, ProtoDefinition* def) {
    char h_name[256], c_name[256], rs_name[256];

    snprintf(h_name,  sizeof(h_name),  "%s.h", cfg->out_base);
    snprintf(c_name,  sizeof(c_name),  "%s.c", cfg->out_base);
    snprintf(rs_name, sizeof(rs_name), "%s.rs", cfg->out_base);

    FILE* h = fopen(h_name, "w");
    FILE* c = fopen(c_name, "w");
    FILE* r = fopen(rs_name, "w");

    generate_c_header(h, def, cfg->out_base);
    generate_c_source(c, def, cfg->out_base);
    generate_rust_bindings(r, def);

    fclose(h);
    fclose(c);
    fclose(r);

    printf("Generated %s, %s, %s\n", h_name, c_name, rs_name);
}

void build_shared_lib(const ToolConfig* cfg) {
    char cmd[512];
    const char* opt = cfg->optimize ? "-O3" : "-O0";

#ifdef _WIN32
    snprintf(cmd, sizeof(cmd),
        "gcc %s.c -shared -o %s.dll %s",
        cfg->out_base, cfg->out_base, opt);
#else
    snprintf(cmd, sizeof(cmd),
        "gcc %s.c -shared -fPIC -o lib%s.so %s",
        cfg->out_base, cfg->out_base, opt);
#endif

    printf("Building: %s\n", cmd);
    int ret = system(cmd);

    if (ret == 0)
        printf("Build success\n");
    else
        printf("Build failed\n");
}

int main(int argc, char** argv) {
    ToolConfig cfg;
    if (!parse_args(argc, argv, &cfg)) {
        print_usage(argv[0]);
        return 1;
    }

    long size;
    char* data = load_file(cfg.proto_file, &size);
    if (!data) {
        perror("fopen");
        return 1;
    }

    ProtoDefinition def = {0};
    Lexer lex;

    lexer_init(&lex, data);
    parse_proto(&lex, &def);
    resolve_types(&def);

    printf("Parsed %d messages and %d enums\n", def.message_count, def.enum_count);

    generate_outputs(&cfg, &def);

    if (cfg.build)
        build_shared_lib(&cfg);

    free(data);
    return 0;
}
