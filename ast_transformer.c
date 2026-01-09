/*
  +----------------------------------------------------------------------+
  | AQL - Abstract Query Language                                        |
  +----------------------------------------------------------------------+
  | Copyright (c) Edmond Dantes                                          |
  +----------------------------------------------------------------------+
*/

#include "php.h"
#include "zend_ast.h"
#include "zend_smart_str.h"
#include "ast_transformer.h"

bool aql_is_sql_string(zend_string *str)
{
	if (!str || ZSTR_LEN(str) < 6) {
		return false;
	}

	const char *s = ZSTR_VAL(str);

	while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') {
		s++;
	}

	if (strncasecmp(s, "SELECT", 6) == 0 ||
	    strncasecmp(s, "INSERT", 6) == 0 ||
	    strncasecmp(s, "UPDATE", 6) == 0 ||
	    strncasecmp(s, "DELETE", 6) == 0 ||
	    strncasecmp(s, "CREATE", 6) == 0 ||
	    strncasecmp(s, "ALTER", 5) == 0 ||
	    strncasecmp(s, "DROP", 4) == 0) {
		return true;
	}

	return false;
}

zend_ast *aql_parse_sql_to_ast(zend_string *sql_code, uint32_t lineno)
{
	zend_ast *array_ast = zend_ast_create_list_0(ZEND_AST_ARRAY);

	zend_ast *key1 = zend_ast_create_zval_from_str(
		zend_string_init("__aql_query", sizeof("__aql_query")-1, 0)
	);
	zval zv_true;
	ZVAL_TRUE(&zv_true);
	zend_ast *val1 = zend_ast_create_zval(&zv_true);
	zend_ast *elem1 = zend_ast_create_2(ZEND_AST_ARRAY_ELEM, val1, key1);
	array_ast = zend_ast_list_add(array_ast, elem1);

	zend_ast *key2 = zend_ast_create_zval_from_str(
		zend_string_init("sql", sizeof("sql")-1, 0)
	);
	zend_ast *val2 = zend_ast_create_zval_from_str(zend_string_copy(sql_code));
	zend_ast *elem2 = zend_ast_create_2(ZEND_AST_ARRAY_ELEM, val2, key2);
	array_ast = zend_ast_list_add(array_ast, elem2);

	return array_ast;
}

void aql_transform_ast(zend_ast **ast_ptr, void *context)
{
	if (!ast_ptr || !*ast_ptr) {
		return;
	}

	zend_ast *ast = *ast_ptr;

	if (ast->kind == ZEND_AST_ZVAL) {
		zval *zv = zend_ast_get_zval(ast);

		if (Z_TYPE_P(zv) == IS_STRING) {
			zend_string *str = Z_STR_P(zv);

			if (aql_is_sql_string(str)) {
				uint32_t lineno = zend_ast_get_lineno(ast);
				*ast_ptr = aql_parse_sql_to_ast(str, lineno);
				return;
			}
		}
	}

	if (zend_ast_is_list(ast)) {
		zend_ast_list *list = zend_ast_get_list(ast);
		for (uint32_t i = 0; i < list->children; i++) {
			if (list->child[i]) {
				aql_transform_ast(&list->child[i], context);
			}
		}
	} else if (!zend_ast_is_special(ast)) {
		uint32_t children = zend_ast_get_num_children(ast);
		for (uint32_t i = 0; i < children; i++) {
			if (ast->child[i]) {
				aql_transform_ast(&ast->child[i], context);
			}
		}
	}
}
