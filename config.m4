PHP_ARG_ENABLE([aql],
  [whether to enable AQL (Abstract Query Language)],
  [AS_HELP_STRING([--enable-aql],
    [Enable AQL support])])

if test "$PHP_AQL" = "yes"; then
  AC_DEFINE([HAVE_AQL], 1, [Whether you have AQL])

  PHP_NEW_EXTENSION([aql],
    [aql.c ast_transformer.c],
    $ext_shared,, -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1)

  PHP_INSTALL_HEADERS([ext/aql], [php_aql.h ast_transformer.h])
fi
