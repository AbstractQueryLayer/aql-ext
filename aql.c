/*
  +----------------------------------------------------------------------+
  | AQL - Abstract Query Language                                        |
  +----------------------------------------------------------------------+
  | Copyright (c) Edmond Dantes                                          |
  +----------------------------------------------------------------------+
*/

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "php.h"
#include "php_ini.h"
#include "ext/standard/info.h"
#include "php_aql.h"
#include "ast_transformer.h"
#include "zend_ast.h"

static zend_ast_process_t original_zend_ast_process = NULL;

ZEND_DECLARE_MODULE_GLOBALS(aql)

PHP_INI_BEGIN()
	STD_PHP_INI_ENTRY("aql.enabled", "1", PHP_INI_SYSTEM, OnUpdateBool, enabled, zend_aql_globals, aql_globals)
PHP_INI_END()

static void php_aql_init_globals(zend_aql_globals *aql_globals)
{
	aql_globals->enabled = 1;
}

static void aql_ast_process_hook(zend_ast *ast)
{
	if (AQL_G(enabled)) {
		aql_transform_ast(&ast, NULL);
	}

	if (original_zend_ast_process) {
		original_zend_ast_process(ast);
	}
}

PHP_MINIT_FUNCTION(aql)
{
	ZEND_INIT_MODULE_GLOBALS(aql, php_aql_init_globals, NULL);
	REGISTER_INI_ENTRIES();

	original_zend_ast_process = zend_ast_process;
	zend_ast_process = aql_ast_process_hook;

	return SUCCESS;
}

PHP_MSHUTDOWN_FUNCTION(aql)
{
	UNREGISTER_INI_ENTRIES();
	zend_ast_process = original_zend_ast_process;

	return SUCCESS;
}

PHP_RINIT_FUNCTION(aql)
{
#if defined(COMPILE_DL_AQL) && defined(ZTS)
	ZEND_TSRMLS_CACHE_UPDATE();
#endif
	return SUCCESS;
}

PHP_RSHUTDOWN_FUNCTION(aql)
{
	return SUCCESS;
}

PHP_MINFO_FUNCTION(aql)
{
	php_info_print_table_start();
	php_info_print_table_header(2, "AQL support", "enabled");
	php_info_print_table_row(2, "AQL version", PHP_AQL_VERSION);
	php_info_print_table_end();

	DISPLAY_INI_ENTRIES();
}

zend_module_entry aql_module_entry = {
	STANDARD_MODULE_HEADER,
	"aql",
	NULL,
	PHP_MINIT(aql),
	PHP_MSHUTDOWN(aql),
	PHP_RINIT(aql),
	PHP_RSHUTDOWN(aql),
	PHP_MINFO(aql),
	PHP_AQL_VERSION,
	STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_AQL
#ifdef ZTS
ZEND_TSRMLS_CACHE_DEFINE()
#endif
ZEND_GET_MODULE(aql)
#endif
