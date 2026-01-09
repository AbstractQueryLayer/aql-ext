--TEST--
AQL: Basic SQL string detection
--SKIPIF--
<?php if (!extension_loaded("aql")) print "skip"; ?>
--FILE--
<?php
// Test 1: Simple SELECT query
$query1 = "SELECT * FROM users";
var_dump($query1);

// Test 2: INSERT query
$query2 = "INSERT INTO users (name, email) VALUES (?, ?)";
var_dump($query2);

// Test 3: Regular string (should NOT be transformed)
$text = "Hello World";
var_dump($text);

// Test 4: Heredoc with SQL
$query3 = <<<SQL
SELECT id, name
FROM products
WHERE active = true
SQL;
var_dump($query3);

?>
--EXPECT--
array(2) {
  ["__aql_query"]=>
  bool(true)
  ["sql"]=>
  string(20) "SELECT * FROM users"
}
array(2) {
  ["__aql_query"]=>
  bool(true)
  ["sql"]=>
  string(47) "INSERT INTO users (name, email) VALUES (?, ?)"
}
string(11) "Hello World"
array(2) {
  ["__aql_query"]=>
  bool(true)
  ["sql"]=>
  string(58) "SELECT id, name
FROM products
WHERE active = true"
}
