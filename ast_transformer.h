/*
  +----------------------------------------------------------------------+
  | AQL - Abstract Query Language                                        |
  +----------------------------------------------------------------------+
  | Copyright (c) Edmond Dantes                                          |
  +----------------------------------------------------------------------+
*/

#ifndef AQL_AST_TRANSFORMER_H
#define AQL_AST_TRANSFORMER_H

#include "php.h"
#include "zend_ast.h"

void aql_transform_ast(zend_ast **ast_ptr, void *context);
bool aql_is_sql_string(zend_string *str);
zend_ast *aql_parse_sql_to_ast(zend_string *sql_code, uint32_t lineno);

#endif
