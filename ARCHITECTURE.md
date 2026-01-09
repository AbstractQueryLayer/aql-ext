# AQL Extension Architecture

## Overview

AQL (Abstract Query Language) is a PHP extension that transforms SQL strings into structured data **at compile-time** using Zend Engine's AST hooks.

## Key Components

### 1. **aql.c** - Main Extension Module

Responsibilities:
- Extension registration (MINIT, MSHUTDOWN, RINIT, RSHUTDOWN)
- AST hook installation
- INI settings management

```c
static void aql_ast_process_hook(zend_ast *ast) {
    // Transform AST
    aql_transform_ast(&ast, NULL);

    // Chain to previous hook
    if (original_zend_ast_process) {
        original_zend_ast_process(ast);
    }
}
```

### 2. **ast_transformer.c/h** - AST Transformation Engine

Responsibilities:
- Recursive AST tree traversal
- SQL string detection
- AST node replacement

#### Key Functions:

**`bool aql_is_sql_string(zend_string *str)`**
- Detects if a string is SQL by checking keywords
- Checks: SELECT, INSERT, UPDATE, DELETE, CREATE, ALTER, DROP

**`zend_ast *aql_parse_sql_to_ast(zend_string *sql, uint32_t lineno)`**
- Parses SQL string into structured data
- Currently returns a simple array (TODO: full parser)
- Future: will generate complete AST for SQL structure

**`void aql_transform_ast(zend_ast **ast_ptr, void *context)`**
- Recursively processes entire AST tree
- Finds `ZEND_AST_ZVAL` nodes with string type
- Replaces SQL strings with array nodes

## Data Flow

```
PHP Code
    ↓
Lexer (Scanner)
    ↓
Parser → AST
    ↓
⚡ AQL AST Hook ⚡  ← WE INTERCEPT HERE
    ↓
    ├─ Find String Literals (ZEND_AST_ZVAL)
    ├─ Check if SQL (aql_is_sql_string)
    ├─ Parse SQL (aql_parse_sql_to_ast)
    └─ Replace AST Node (array instead of string)
    ↓
Compiler → Opcodes
    ↓
Opcache (cached with transformations)
    ↓
Execution
```

## AST Hook Mechanism

### What is `zend_ast_process`?

```c
typedef void (*zend_ast_process_t)(zend_ast *ast);
extern ZEND_API zend_ast_process_t zend_ast_process;
```

Global hook called **once per file** after parsing, before compilation.

### Hook Installation

In `PHP_MINIT_FUNCTION(aql)`:

```c
// Save original hook
original_zend_ast_process = zend_ast_process;

// Install our hook
zend_ast_process = aql_ast_process_hook;
```

### Hook Chaining

```c
static void aql_ast_process_hook(zend_ast *ast) {
    // Our processing
    aql_transform_ast(&ast, NULL);

    // Call previous hook (important!)
    if (original_zend_ast_process) {
        original_zend_ast_process(ast);
    }
}
```

This allows multiple extensions to use AST hooks.

## AST Node Types

### Relevant Node Types for AQL:

```c
ZEND_AST_ZVAL              // String literals, numbers, etc.
ZEND_AST_ARRAY             // Array expressions
ZEND_AST_ARRAY_ELEM        // Array element (key => value)
ZEND_AST_ENCAPS_LIST       // Heredoc with interpolation
ZEND_AST_STMT_LIST         // List of statements
```

### Detection Logic

```c
if (ast->kind == ZEND_AST_ZVAL) {
    zval *zv = zend_ast_get_zval(ast);

    if (Z_TYPE_P(zv) == IS_STRING) {
        zend_string *str = Z_STR_P(zv);

        if (aql_is_sql_string(str)) {
            // TRANSFORM!
            *ast_ptr = aql_parse_sql_to_ast(str, lineno);
        }
    }
}
```

## Transformation Example

### Input PHP Code:

```php
$query = "SELECT * FROM users";
```

### AST Before AQL:

```
ZEND_AST_ASSIGN
├─ left: ZEND_AST_VAR ($query)
└─ right: ZEND_AST_ZVAL (IS_STRING: "SELECT * FROM users")
```

### AST After AQL:

```
ZEND_AST_ASSIGN
├─ left: ZEND_AST_VAR ($query)
└─ right: ZEND_AST_ARRAY
     ├─ ZEND_AST_ARRAY_ELEM
     │  ├─ key: "__aql_query"
     │  └─ value: true
     └─ ZEND_AST_ARRAY_ELEM
        ├─ key: "sql"
        └─ value: "SELECT * FROM users"
```

### Compiled Opcodes:

```
INIT_ARRAY      2
ADD_ARRAY_ELEMENT "__aql_query", true
ADD_ARRAY_ELEMENT "sql", "SELECT * FROM users"
ASSIGN          $query
```

## Performance Characteristics

### Compile-Time Processing

✅ **Overhead only during compilation**
- First run: parsing happens
- Subsequent runs: opcache serves cached result
- Zero runtime overhead

### Memory Usage

- AST nodes allocated from arena (fast, no individual frees needed)
- Transformed arrays become part of compiled opcodes
- No extra runtime memory

### Opcache Compatibility

✅ **Fully compatible**
- Transformations cached in opcache
- Same result every time (deterministic)
- No runtime variability

## Limitations & Future Work

### Current Limitations

1. **Heredoc Label Lost**
   - After parsing, heredoc becomes plain string
   - Cannot distinguish `<<<SQL` from `<<<HTML`
   - **Solution**: Use keyword detection instead

2. **No Runtime Values**
   - AST transformation is compile-time only
   - Cannot access runtime variables
   - Cannot do dynamic SQL analysis

3. **Simple Parser**
   - Current: keyword detection only
   - Future: full SQL parser

### Roadmap

#### Phase 2: Full SQL Parser

```c
typedef struct {
    char *type;           // "SELECT", "INSERT", etc.
    aql_column_list *columns;
    aql_table_list *from;
    aql_expr *where;
    aql_order_list *order_by;
    // ...
} aql_parsed_sql;

aql_parsed_sql *aql_parse_full(zend_string *sql);
```

#### Phase 3: Query Builder AST

Generate optimized builder code:

```php
// Input
$q = "SELECT id, name FROM users WHERE active = 1";

// Generated AST
$q = (new QueryBuilder())
    ->select(['id', 'name'])
    ->from('users')
    ->where('active', '=', 1);
```

## Extension Points

### Adding Custom SQL Keywords

In `aql_is_sql_string()`:

```c
if (strncasecmp(s, "SELECT", 6) == 0 ||
    strncasecmp(s, "INSERT", 6) == 0 ||
    strncasecmp(s, "CUSTOM", 6) == 0) {  // Add here
    return true;
}
```

### Custom AST Generation

Override `aql_parse_sql_to_ast()` to generate different structures.

### Hooks for User Code

Future: Allow PHP callbacks:

```php
aql_register_parser(function($sql) {
    // Custom parsing logic
    return ['type' => 'custom', 'sql' => $sql];
});
```

## Security Considerations

### No SQL Injection Risk

- Transformation happens at **compile-time**
- No runtime query execution
- SQL strings preserved as-is in arrays

### No Eval Risks

- Pure AST transformation
- No code execution during transformation
- Deterministic output

## Testing Strategy

### Unit Tests

Test individual functions:
- `aql_is_sql_string()` - detection accuracy
- `aql_parse_sql_to_ast()` - parser correctness

### Integration Tests (.phpt)

Test full transformation:
- String detection
- Heredoc support
- Array generation
- Edge cases

### Performance Tests

Measure:
- Compile-time overhead
- Memory usage
- Opcache efficiency

## Debug Tools

### Enable Debug Mode

```bash
CFLAGS="-g -O0 -DAQL_DEBUG" ./configure
make
```

### Add Debug Prints

```c
#ifdef AQL_DEBUG
php_printf("AQL: Found SQL string: %s\n", ZSTR_VAL(str));
#endif
```

### GDB Debugging

```bash
gdb php
(gdb) break aql_transform_ast
(gdb) run test.php
```

## References

- [Zend Engine AST Documentation](https://wiki.php.net/rfc/abstract_syntax_tree)
- [PHP Extension Writing](https://www.phpinternalsbook.com/)
- [PHP AST Explorer](https://github.com/nikic/php-ast)
