// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <list>
#include <regex>
#include <string>

#include <test_regex_support.hpp>

using namespace std;
using namespace std::regex_constants;

regex_fixture g_regexTester;

void test_dev10_449367_case_insensitivity_should_work() {
    g_regexTester.should_match("a", "a");
    g_regexTester.should_not_match("A", "a");
    g_regexTester.should_not_match("a", "A");
    g_regexTester.should_match("A", "A");

    g_regexTester.should_match("a", "[a]");
    g_regexTester.should_not_match("A", "[a]");
    g_regexTester.should_not_match("a", "[A]");
    g_regexTester.should_match("A", "[A]");

    g_regexTester.should_match("a", "[a-z]");
    g_regexTester.should_not_match("A", "[a-z]");
    g_regexTester.should_not_match("a", "[A-Z]");
    g_regexTester.should_match("A", "[A-Z]");

    g_regexTester.should_match("meow", "[a-z]+");
    g_regexTester.should_not_match("MeOw", "[a-z]+");
    g_regexTester.should_not_match("MEOW", "[a-z]+");
    g_regexTester.should_not_match("meow", "[A-Z]+");
    g_regexTester.should_not_match("MeOw", "[A-Z]+");
    g_regexTester.should_match("MEOW", "[A-Z]+");

    g_regexTester.should_match("a", "a", ECMAScript | icase);
    g_regexTester.should_match("A", "a", ECMAScript | icase);
    g_regexTester.should_match("a", "A", ECMAScript | icase);
    g_regexTester.should_match("A", "A", ECMAScript | icase);

    g_regexTester.should_match("a", "[a]", ECMAScript | icase);
    g_regexTester.should_match("A", "[a]", ECMAScript | icase);
    g_regexTester.should_match("a", "[A]", ECMAScript | icase);
    g_regexTester.should_match("A", "[A]", ECMAScript | icase);

    g_regexTester.should_match("a", "[a-z]", ECMAScript | icase);
    g_regexTester.should_match("A", "[a-z]", ECMAScript | icase);
    g_regexTester.should_match("a", "[A-Z]", ECMAScript | icase);
    g_regexTester.should_match("A", "[A-Z]", ECMAScript | icase);

    g_regexTester.should_match("meow", "[a-z]+", ECMAScript | icase);
    g_regexTester.should_match("MeOw", "[a-z]+", ECMAScript | icase);
    g_regexTester.should_match("MEOW", "[a-z]+", ECMAScript | icase);
    g_regexTester.should_match("meow", "[A-Z]+", ECMAScript | icase);
    g_regexTester.should_match("MeOw", "[A-Z]+", ECMAScript | icase);
    g_regexTester.should_match("MEOW", "[A-Z]+", ECMAScript | icase);
}

void test_dev11_462743_regex_collate_should_not_disable_regex_icase() {
    g_regexTester.should_not_match("kitty", "KITTY");
    g_regexTester.should_match("kitty", "KITTY", ECMAScript | icase);
    g_regexTester.should_match("kitty", "KITTY", ECMAScript | icase | regex::collate);

    g_regexTester.should_not_match("KITTY", "kitty", ECMAScript);
    g_regexTester.should_match("KITTY", "kitty", ECMAScript | icase);
    g_regexTester.should_match("KITTY", "kitty", ECMAScript | icase | regex::collate);
}

void test_dev10_448906_regex_infinite_loops_incorrect_results() {
    // ECMA-262 15.10.2.5 "Term":
    // Step 1 of the RepeatMatcher's closure d states that, once the minimum number
    // of repetitions has been satisfied, any more expansions of Atom that match
    // the empty string are not considered for further repetitions.
    g_regexTester.should_capture("xyyxxxyyyy", "(x|y*)+", "yyyy");
    g_regexTester.should_capture("xyyxxxyyyy", "(x|y+)+", "yyyy");
    g_regexTester.should_capture("xyyxxxyyyy", "(x|y*?)+", "y");
    g_regexTester.should_capture("xyyxxxyyyy", "(x|y+?)+", "y");
}

void test_dev10_505773_regex_should_accept_empty_alternations() {
    g_regexTester.should_not_match("a", "");
    g_regexTester.should_not_match("b", "");
    g_regexTester.should_not_match("ab", "");

    g_regexTester.should_match("", "a|");
    g_regexTester.should_match("a", "a|");
    g_regexTester.should_not_match("b", "a|");
    g_regexTester.should_not_match("ab", "a|");

    g_regexTester.should_match("", "|b");
    g_regexTester.should_not_match("a", "|b");
    g_regexTester.should_match("b", "|b");
    g_regexTester.should_not_match("ab", "|b");

    g_regexTester.should_not_match("", "a|b");
    g_regexTester.should_match("a", "a|b");
    g_regexTester.should_match("b", "a|b");
    g_regexTester.should_not_match("ab", "a|b");

    g_regexTester.should_match("", "|");
    g_regexTester.should_not_match("a", "|");
    g_regexTester.should_not_match("b", "|");
    g_regexTester.should_not_match("ab", "|");
}

void test_dev11_821930_literal_dollar_replacement_characters() {
    // Also test DevDiv-821930 "<regex>: match_results formatting: _Format_default increment error [libs-conformance]"

    // N3797 28.5.2 [re.matchflag]:
    // Element: format_default
    // Effect(s) if set: When a regular expression match is to be replaced by a new string,
    // the new string shall be constructed using the rules used by the ECMAScript replace
    // function in ECMA-262, part 15.5.4.11 String.prototype.replace. In addition, during
    // search and replace operations all non-overlapping occurrences of the regular expression
    // shall be located and replaced, and sections of the input that did not match the
    // expression shall be copied unchanged to the output string.

    // ECMA-262 15.5.4.11:
    // A $ in newstring that does not match any of the forms below is left as is.
    // Characters  Replacement text
    // $$          $
    // $&          The matched substring.
    // $`?         The portion of string that precedes the matched substring.
    // $'?         The portion of string that follows the matched substring.
    // $n          The nth capture, where n is a single digit 1-9 and $n is not followed by a decimal digit.
    //             If n<=m and the nth capture is undefined, use the empty string instead.
    //             If n>m, the result is implementation-defined.
    // $nn         The nnth capture, where nn is a two-digit decimal number 01-99.
    //             If nn<=m and the nnth capture is undefined, use the empty string instead.
    //             If nn>m, the result is implementation-defined.

    // N3797 28.5.2 [re.matchflag]:
    // Element: format_sed
    // Effect(s) if set: When a regular expression match is to be replaced by a new string,
    // the new string shall be constructed using the rules used by the sed utility in POSIX.

    // POSIX.1-2008:
    // The replacement string shall be scanned from beginning to end. An <ampersand> ( '&' ) appearing
    // in the replacement shall be replaced by the string matching the BRE. The special meaning of '&'
    // in this context can be suppressed by preceding it by a <backslash>. The characters "\n", where
    // n is a digit, shall be replaced by the text matched by the corresponding back-reference expression.
    // If the corresponding back-reference expression does not match, then the characters "\n" shall be
    // replaced by the empty string. The special meaning of "\n" where n is a digit in this context, can
    // be suppressed by preceding it by a <backslash>. For each other <backslash> encountered, the
    // following character shall lose its special meaning (if any). The meaning of a <backslash>
    // immediately followed by any character other than '&', <backslash>, a digit, or the delimiter
    // character used for this command, is unspecified.

    const string s("abcdefghijklmnopqrstuvwxyz");
    const string r("d(e.)(g.)(i.)(k)(.)(m)(.)(o)(.)(q.)(s.)(u.)w");

    g_regexTester.should_replace_to(s, r,
        "<$$><$$1><$$$$><$&><$`><$'><$1><$2><$8><$9>($01)($02)($08)($09)<$10><$11><$12><$114>[$0][$00][$007][$X]$",
        format_default | format_no_copy,
        "<$><$1><$$><defghijklmnopqrstuvw><abc><xyz><ef><gh><o><p>(ef)(gh)(o)(p)<qr><st><uv><st4>[$0][$00][$007][$X]$");

    g_regexTester.should_replace_to(s, r, R"(<\\><\\1><\\\\><&><\&><\1><\2><\8><\9><\12>(\0)(\03)(\X)\)",
        format_sed | format_no_copy,
        R"(<\><\1><\\><defghijklmnopqrstuvw><&><ef><gh><o><p><ef2>(defghijklmnopqrstuvw)(defghijklmnopqrstuvw3)(X))");

    const string s2("aabbccddee");
    const string r2("(b.)(c.)(d.)");

    g_regexTester.should_replace_to(s2, r2, R"(<$1><$2><$3><$4>)", format_default | format_no_copy, "<bb><cc><dd><>");
    g_regexTester.should_replace_to(s2, r2, R"(<\1><\2><\3><\4>)", format_sed | format_no_copy, "<bb><cc><dd><>");
}

void test_dev10_514062_regex_should_throw_regex_error_rather_than_crash_for_bogus_character_classes() {
    g_regexTester.should_throw("[[::]]", error_ctype);
    g_regexTester.should_throw("[[..]]", error_collate);
    g_regexTester.should_throw("[[==]]", error_collate);

    g_regexTester.should_throw("[[:::]]", error_ctype);
    g_regexTester.should_throw("[[.:.]]", error_collate);
    g_regexTester.should_throw("[[=:=]]", error_collate);

    g_regexTester.should_throw("[[:.:]]", error_ctype);
    g_regexTester.should_throw("[[...]]", error_collate);
    g_regexTester.should_throw("[[=.=]]", error_collate);

    g_regexTester.should_throw("[[:=:]]", error_ctype);
    g_regexTester.should_throw("[[.=.]]", error_collate);
    g_regexTester.should_throw("[[===]]", error_collate);

    g_regexTester.should_throw("[[:a:b:]]", error_ctype);
    g_regexTester.should_throw("[[.a:b.]]", error_collate);
    g_regexTester.should_throw("[[=a:b=]]", error_collate);

    g_regexTester.should_throw("[[:a.b:]]", error_ctype);
    g_regexTester.should_throw("[[.a.b.]]", error_collate);
    g_regexTester.should_throw("[[=a.b=]]", error_collate);

    g_regexTester.should_throw("[[:a=b:]]", error_ctype);
    g_regexTester.should_throw("[[.a=b.]]", error_collate);
    g_regexTester.should_throw("[[=a=b=]]", error_collate);
}

void test_dev10_767618_nested_quantifiers_should_match() {
    g_regexTester.should_match(
        "some random sub.srt:ANSI:regexp", "^\"?([^\":]+?)\"?(?::\"?([^\":]+?)\"?(?::\"?([^\":]+?)\"?)?)?$");

    g_regexTester.should_match("kittens", "(.+?)?");

    g_regexTester.should_match("aaaaaa", "(a+)?aaa");
}

void test_dev11_291918_more_nested_quantifiers_should_match() {
    const string r1 = "^([\\w|-]*)(((\\.)([\\w|-]+))*)(\\.)?(devices|ra)(-(.+))?(\\.)(live)(-int)?(\\.)(com/)(.*)";
    g_regexTester.should_match("server.ra-df.live.com/", r1);
    g_regexTester.should_match("abcz", "(a.+)?z");

    const string r2 = "^npt=(?:(?:(?:(?:(\\d+(?:\\.\\d+)?)|((?:\\d+):(?:[0-5]\\d):(?:[0-5]\\d(?:\\."
                      "\\d+)?))))-(?:(?:(\\d+(?:\\.\\d+)?)|((?:\\d+):(?:[0-5]\\d):(?:[0-5]\\d(?:\\.\\d+)?))))?)|"
                      "(-(?:(?:(?:\\d+(?:\\.\\d+)?)|(?:(?:\\d+):(?:[0-5]\\d):(?:[0-5]\\d(?:\\.\\d+)?))))))";
    g_regexTester.should_match("npt=30:23:15-40:28:10", r2);
    g_regexTester.should_match("npt=40-40:28:10", r2);

    const string r3 = "(\\d+(\\.\\d+)?|\\d+:[0-5]\\d:[0-5]\\d(\\.\\d+)?)-(\\d+(\\.\\d+)?|\\d+:[0-5]\\"
                      "d:[0-5]\\d(\\.\\d+)?)?|-(\\d+(\\.\\d+)?|\\d+:[0-5]\\d:[0-5]\\d(\\.\\d+)?)";
    g_regexTester.should_match("30:23:15-40:28:10", r3);
    g_regexTester.should_match("40-40:28:10", r3);

    g_regexTester.should_match("xxy", "(x+|x+y)?");
}

void test_VSO_167760_nested_quantifiers_should_not_infinite_loop() {
    g_regexTester.should_match("12345678901;phonecontext=IndiaDialPlan", R"(1?([2-9]\d\d[2-9]\d{6})(\s*\S*)*)");
}

void test_DDB_153116_replacements() {
    g_regexTester.should_replace_to("abc def def ghi", "^", "X", format_default, "Xabc def def ghi");
    g_regexTester.should_replace_to("abc def def ghi", "$", "X", format_default, "abc def def ghiX");
    g_regexTester.should_replace_to("abc  def def  ghi", "\\b", "X", format_default, "XabcX  XdefX XdefX  XghiX");
    g_regexTester.should_replace_to("abc  def def  ghi", "\\B", "X", format_default, "aXbXc X dXeXf dXeXf X gXhXi");
    g_regexTester.should_replace_to("abc def def ghi", "(?=ef)", "X", format_default, "abc dXef dXef ghi");
    g_regexTester.should_replace_to("abc def def ghi", "(?!ef)", "X", format_default, "XaXbXcX XdeXfX XdeXfX XgXhXiX");
}

void test_DDB_169529_replacements() {
    g_regexTester.should_replace_to("if (b) { ++v[i]; }", "[\\.\\*\\+\\?\\|\\^\\$\\(\\)\\[\\]\\{\\}\\\\]", "\\$&",
        format_default, "if \\(b\\) \\{ \\+\\+v\\[i\\]; \\}");
    g_regexTester.should_replace_to("AAAAAAAAAA", "A", "x", format_default, "xxxxxxxxxx");
    g_regexTester.should_replace_to("ABRACADABRA", "..A", "***", format_default, "A***C******");
}

void test_dev11_900202_regex_should_accept_backreferences() {
    const string pattern(R"(([a-z]+)([0-9]+)<\2><\1>)");
    g_regexTester.should_match("abc123<123><abc>", pattern);
    g_regexTester.should_not_match("abc123<456><xyz>", pattern);
}

void test_dev11_900202_regex_should_throw_for_self_referencing_backreferences() {
    g_regexTester.should_throw(R"(aaa(bbb)\2ccc)", error_backref);
    g_regexTester.should_throw(R"(ddd(eee\1)fff)", error_backref);
}

void test_dev10_897466_regex_should_support_more_than_31_capture_groups() {
    g_regexTester.should_replace_to(
        // subject
        "1x4x9x16x25x36x49x64x81x100x121x144x169x196x225x256x"
        "289x324x361x400x441x484x529x576x625x676x729x784x841x"
        "900x961x1024x1089x1156x1225x1296x1369x1444x1521x1600x"
        "1681x1764x1849x1936x2025x2116x2209x2304x2401x2500x2601x"
        "2704x2809x2916x3025x3136x3249x3364x3481x3600x3721x3844x"
        "3969x4096x4225x4356x4489x4624x4761x4900x5041x5184x5329x"
        "5476x5625x5776x5929x6084x6241x6400x6561x6724x6889x7056x"
        "7225x7396x7569x7744x7921x8100x8281x8464x8649x8836x9025x"
        "9216x9409x9604x9801x",
        // pattern
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x"
        "(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x(\\d+)x",
        // format
        "$99,$98,$97,$96,$95,$94,$93,$92,$91,$90,"
        "$89,$88,$87,$86,$85,$84,$83,$82,$81,$80,"
        "$79,$78,$77,$76,$75,$74,$73,$72,$71,$70,"
        "$69,$68,$67,$66,$65,$64,$63,$62,$61,$60,"
        "$59,$58,$57,$56,$55,$54,$53,$52,$51,$50,"
        "$49,$48,$47,$46,$45,$44,$43,$42,$41,$40,"
        "$39,$38,$37,$36,$35,$34,$33,$32,$31,$30,"
        "$29,$28,$27,$26,$25,$24,$23,$22,$21,$20,"
        "$19,$18,$17,$16,$15,$14,$13,$12,$11,$10,"
        "$9,$8,$7,$6,$5,$4,$3,$2,$1,",
        // flags
        format_default,
        // expected
        "9801,9604,9409,9216,9025,8836,8649,8464,8281,8100,7921,"
        "7744,7569,7396,7225,7056,6889,6724,6561,6400,6241,6084,"
        "5929,5776,5625,5476,5329,5184,5041,4900,4761,4624,4489,"
        "4356,4225,4096,3969,3844,3721,3600,3481,3364,3249,3136,"
        "3025,2916,2809,2704,2601,2500,2401,2304,2209,2116,2025,"
        "1936,1849,1764,1681,1600,1521,1444,1369,1296,1225,1156,"
        "1089,1024,961,900,841,784,729,676,625,576,529,484,441,"
        "400,361,324,289,256,225,196,169,144,121,100,81,64,49,"
        "36,25,16,9,4,1,");
}

void test_regex_should_throw_for_lookbehind() {
    g_regexTester.should_throw(R"((?<=abc))", error_badrepeat);
    g_regexTester.should_throw(R"((?<!abc))", error_badrepeat);
}

void test_regex_simple_loop_detection_enters_alternations_and_assertions() {
    // Starting with test_VSO_167760_nested_quantifiers_should_not_infinite_loop above,
    // which depends on _Simple_loop detection.

    // If simple loop detection didn't enter both if branches, this would infinite loop:
    g_regexTester.should_match("12345678923;phonecontext=IndiaDialPlan",
        // This branch doesn't match due to the x in the middle
        R"(1?([2-9]\d\d[2-9]\d{6})x(\s*\S*)*)"
        "|"
        // This branch will match
        R"(1?([2-9]\d\d[2-9]\d{6})(\s*\S*)*)");

    // If simple loop detection doesn't enter assertions, the following would break
    // for the same reason:
    g_regexTester.should_match("12345678923;phonecontext=IndiaDialPlan",
        R"(1(?=1?([2-9]\d\d[2-9]\d{6})(\s*\S*)*)2345678923;phonecontext=IndiaDialPlan)");
    g_regexTester.should_not_match("12345678923;phonecontext=IndiaDialPlan",
        R"(1(?!1?([2-9]\d\d[2-9]\d{6})(\s*\S*)*)2345678923;phonecontext=IndiaDialPlan)");
}

void test_VSO_159685_trailing_escape_should_throw_error_escape() {
    g_regexTester.should_throw(R"(\)", error_escape);
    g_regexTester.should_throw(R"([\)", error_escape);
}

void test_dev11_658169_regex_universe_character_classes_should_match_correctly() {
    g_regexTester.should_not_match("X", "[]");
    g_regexTester.should_not_match("#", "[]");
    g_regexTester.should_not_match("\n", "[]");

    g_regexTester.should_match("X", "[^]");
    g_regexTester.should_match("#", "[^]");
    g_regexTester.should_match("\n", "[^]");

    g_regexTester.should_match("X", R"([\w\W])");
    g_regexTester.should_match("#", R"([\w\W])");
    g_regexTester.should_match("\n", R"([\w\W])");
}

void test_VSO_101318_ECMAScript_identity_escapes_should_be_lax() {
    // Test the ambiguous cases that we now want to accept
    g_regexTester.should_match("z", "\\z");
    g_regexTester.should_match("\xB5", "\\\xB5"); // \xB5 is the micro symbol in Latin-1
    // ES6 explicitly says "but not c" so this should fail
    g_regexTester.should_throw("\\c", error_escape);
    // Make sure w s and d still do what they're supposed to
    g_regexTester.should_match("1", "\\d");
    g_regexTester.should_match("a", "\\D");
    g_regexTester.should_match(" ", "\\s");
    g_regexTester.should_match("a", "\\S");
    g_regexTester.should_match("a", "\\w");
    g_regexTester.should_match(" ", "\\W");
    // Make sure the SyntaxCharacter s are identity escapes
    g_regexTester.should_match("^", "\\^");
    g_regexTester.should_match("$", "\\$");
    g_regexTester.should_match(R"(\)", R"(\\)");
    g_regexTester.should_match(".", "\\.");
    g_regexTester.should_match("*", "\\*");
    g_regexTester.should_match("+", "\\+");
    g_regexTester.should_match("?", "\\?");
    g_regexTester.should_match("(", "\\(");
    g_regexTester.should_match(")", "\\)");
    g_regexTester.should_match("[", "\\[");
    g_regexTester.should_match("]", "\\]");
    g_regexTester.should_match("{", "\\{");
    g_regexTester.should_match("}", "\\}");
    g_regexTester.should_match("|", "\\|");
    // / is explicitly called out as being allowed for Unicode IdentityEscape
    g_regexTester.should_match("/", "\\/");
    // Make sure "limited file escapes" still operate
    g_regexTester.should_match("\f", R"(\f)");
    g_regexTester.should_match("\n", R"(\n)");
    g_regexTester.should_match("\r", R"(\r)");
    g_regexTester.should_match("\t", R"(\t)");
    g_regexTester.should_match("\v", R"(\v)");
    // Make sure Unicode and hex escapes still are special
    g_regexTester.should_throw("\\u", error_escape);
    g_regexTester.should_throw("\\x", error_escape);
}

void test_VSO_208146_regex_should_special_case_optional_as_non_quantifier() {
    // This tests that we can engage the "simple loop" optimization for a quantifier inside of a ?
    // (before this change, the following match would have triggered a stack overflow)
    // This example came from a customer
    g_regexTester.should_match(
        R"(runLevel@Win32([],"levels/WorkflowTests/TestLevel_Main","TestLevel_Main",True,True,False,False,False,False,)"
        R"(True,False,True,False,False,False,False,False,False,False,True,False,True,False,False,False,False,False,-1,)"
        R"(1052520,"7155349B","Globals/Sound/AudioSystem","Sound/VoiceOverSystem","","","","",ExecutionMode_GameView,P)"
        R"(layAsMode_ClientAndServer,RunLevelConfigType_AutoAssign,Hardware_Autodetect,596,1742,[],""," ",False,False,)"
        R"("",False,00000000-0000-0000-0000-000000000000,"","","",3,1,"Sequential",30,True,1,1,"png","Single",False,Tr)"
        R"(ue,False,False,0,0,1,False,True,False,False,False,CllNone,0,0,0,0,False,False,False,0,"",1,False))",
        R"((([^:]*):)?(.*?)(@(.*?))?(\(.*\))$)");
}

void test_case_VSO_208146_regex_smoke_test_rewritten_zero_or_one_quantifier(const string& quantifier) {
    const string ecmaPattern = "before(x)" + quantifier + "?(x)" + quantifier;
    const regex ecma(ecmaPattern, ECMAScript);
    cmatch results;
    g_regexTester.verify(regex_match("before", results, ecma));
    g_regexTester.verify(results[0] == "before");
    g_regexTester.verify(!results[1].matched);
    g_regexTester.verify(!results[2].matched);
    g_regexTester.verify(results.size() == 3);
    g_regexTester.verify(regex_match("beforex", results, ecma));
    g_regexTester.verify(results[0] == "beforex");
    g_regexTester.verify(!results[1].matched);
    g_regexTester.verify(results[2] == "x");
    g_regexTester.verify(results.size() == 3);
    g_regexTester.verify(regex_match("beforexx", results, ecma));
    g_regexTester.verify(results[0] == "beforexx");
    g_regexTester.verify(results[1] == "x");
    g_regexTester.verify(results[2] == "x");
    g_regexTester.verify(results.size() == 3);

    const string erePattern = "b" + quantifier + "(ba)*";
    const regex ere(erePattern, extended);
    g_regexTester.verify(regex_search("", results, ere));
    g_regexTester.verify(results[0].matched);
    g_regexTester.verify(results[0] == "");
    g_regexTester.verify(!results[1].matched);
    g_regexTester.verify(results.size() == 2);
    g_regexTester.verify(regex_search("b", results, ere));
    g_regexTester.verify(results[0] == "b");
    g_regexTester.verify(!results[1].matched);
    g_regexTester.verify(results.size() == 2);
    // Note that in the following ? must give up its match in order for the overall match to be longest
    // (ECMA would match only "b")
    g_regexTester.verify(regex_search("baba", results, ere));
    g_regexTester.verify(results[0] == "baba");
    g_regexTester.verify(results[1] == "ba");
    g_regexTester.verify(results.size() == 2);
}

void test_VSO_208146_regex_smoke_test_rewritten_op_question() {
    test_case_VSO_208146_regex_smoke_test_rewritten_zero_or_one_quantifier("?");
}

void test_VSO_208146_regex_smoke_test_rewritten_explicit_quantifier() {
    test_case_VSO_208146_regex_smoke_test_rewritten_zero_or_one_quantifier("{0,1}");
}

void test_VSO_225160_match_bol_flag() {
    // After implementation of LWG-2503/GH-73: These tests make sure that
    // we consistently implement the "multiline" option for ECMAScript
    // (whether the ECMAScript flag is included or not)
    for (syntax_option_type syntax : {multiline, ECMAScript | multiline}) {
        for (string line_terminator : {"\n", "\r"}) {
            const test_regex emptyAnchor(&g_regexTester, R"(^)", syntax);
            emptyAnchor.should_search_match("", "");
            emptyAnchor.should_search_fail("", match_not_bol);
            emptyAnchor.should_search_match(line_terminator, "");
            emptyAnchor.should_search_match(line_terminator, "", match_not_bol);

            const test_regex beginCd(&g_regexTester, R"(^cd)", syntax);
            beginCd.should_search_match("ab" + line_terminator + "cdefg", "cd");
            beginCd.should_search_match("ab" + line_terminator + "cdefg", "cd", match_not_bol);

            beginCd.should_search_match("cdefg", "cd");
            beginCd.should_search_fail("cdefg", match_not_bol);
            beginCd.should_search_match(line_terminator + "cdefg", "cd");
            beginCd.should_search_match(line_terminator + "cdefg", "cd", match_not_bol);

            beginCd.should_search_fail("ab" + line_terminator + "xcdefg");
            beginCd.should_search_fail("ab" + line_terminator + "xcdefg", match_not_bol);
        }

        for (wstring line_terminator :
            {L"\n", L"\r", L"\u2028", L"\u2029"}) { // U+2028 LINE SEPARATOR, U+2029 PARAGRAPH SEPARATOR
            const test_wregex emptyAnchor(&g_regexTester, LR"(^)", syntax);
            emptyAnchor.should_search_match(L"", L"");
            emptyAnchor.should_search_fail(L"", match_not_bol);
            emptyAnchor.should_search_match(line_terminator, L"");
            emptyAnchor.should_search_match(line_terminator, L"", match_not_bol);

            const test_wregex beginCd(&g_regexTester, LR"(^cd)", syntax);
            beginCd.should_search_match(L"ab" + line_terminator + L"cdefg", L"cd");
            beginCd.should_search_match(L"ab" + line_terminator + L"cdefg", L"cd", match_not_bol);

            beginCd.should_search_match(L"cdefg", L"cd");
            beginCd.should_search_fail(L"cdefg", match_not_bol);
            beginCd.should_search_match(line_terminator + L"cdefg", L"cd");
            beginCd.should_search_match(line_terminator + L"cdefg", L"cd", match_not_bol);

            beginCd.should_search_fail(L"ab" + line_terminator + L"xcdefg");
            beginCd.should_search_fail(L"ab" + line_terminator + L"xcdefg", match_not_bol);
        }
    }
}

void test_VSO_225160_match_eol_flag() {
    // Ditto multiline comment
    for (syntax_option_type syntax : {multiline, ECMAScript | multiline}) {
        for (string line_terminator : {"\n", "\r"}) {
            const test_regex emptyAnchor(&g_regexTester, R"($)", syntax);
            emptyAnchor.should_search_match("", "");
            emptyAnchor.should_search_fail("", match_not_eol);
            emptyAnchor.should_search_match(line_terminator, "");
            emptyAnchor.should_search_match(line_terminator, "", match_not_eol);

            const test_regex cdEnd(&g_regexTester, R"(cd$)", syntax);
            cdEnd.should_search_match("abcd" + line_terminator + "efg", "cd");
            cdEnd.should_search_match("abcd" + line_terminator + "efg", "cd", match_not_eol);

            cdEnd.should_search_match("abcd", "cd");
            cdEnd.should_search_fail("abcd", match_not_eol);
            cdEnd.should_search_match("abcd" + line_terminator, "cd");
            cdEnd.should_search_match("abcd" + line_terminator, "cd", match_not_eol);

            cdEnd.should_search_fail("abcdx" + line_terminator + "efg");
            cdEnd.should_search_fail("abcdx" + line_terminator + "efg", match_not_eol);
        }

        for (wstring line_terminator :
            {L"\n", L"\r", L"\u2028", L"\u2029"}) { // U+2028 LINE SEPARATOR, U+2029 PARAGRAPH SEPARATOR
            const test_wregex emptyAnchor(&g_regexTester, LR"($)", syntax);
            emptyAnchor.should_search_match(L"", L"");
            emptyAnchor.should_search_fail(L"", match_not_eol);
            emptyAnchor.should_search_match(line_terminator, L"");
            emptyAnchor.should_search_match(line_terminator, L"", match_not_eol);

            const test_wregex cdEnd(&g_regexTester, LR"(cd$)", syntax);
            cdEnd.should_search_match(L"abcd" + line_terminator + L"efg", L"cd");
            cdEnd.should_search_match(L"abcd" + line_terminator + L"efg", L"cd", match_not_eol);

            cdEnd.should_search_match(L"abcd", L"cd");
            cdEnd.should_search_fail(L"abcd", match_not_eol);
            cdEnd.should_search_match(L"abcd" + line_terminator, L"cd");
            cdEnd.should_search_match(L"abcd" + line_terminator, L"cd", match_not_eol);

            cdEnd.should_search_fail(L"abcdx" + line_terminator + L"efg");
            cdEnd.should_search_fail(L"abcdx" + line_terminator + L"efg", match_not_eol);
        }
    }
}

void test_VSO_226914_word_boundaries() {
    const test_regex emptyAnchor(&g_regexTester, R"(\b)");
    emptyAnchor.should_search_fail("");
    emptyAnchor.should_search_fail("", match_not_bow);
    emptyAnchor.should_search_fail("", match_not_eow);
    emptyAnchor.should_search_fail("", match_not_bow | match_not_eow);

    const test_regex wordCd(&g_regexTester, R"(\bcd)");
    wordCd.should_search_match("cd", "cd");
    wordCd.should_search_fail("cd", match_not_bow);
    wordCd.should_search_match("cd", "cd", match_not_eow);
    wordCd.should_search_fail("cd", match_not_bow | match_not_eow);
    wordCd.should_search_match("#cd", "cd");
    wordCd.should_search_match("#cd", "cd", match_not_bow);
    wordCd.should_search_match("#cd", "cd", match_not_eow);
    wordCd.should_search_match("#cd", "cd", match_not_bow | match_not_eow);

    const test_regex cdWord(&g_regexTester, R"(cd\b)");
    cdWord.should_search_match("cd", "cd");
    cdWord.should_search_match("cd", "cd", match_not_bow);
    cdWord.should_search_fail("cd", match_not_eow);
    cdWord.should_search_fail("cd", match_not_bow | match_not_eow);
    cdWord.should_search_match("cd#", "cd");
    cdWord.should_search_match("cd#", "cd", match_not_bow);
    cdWord.should_search_match("cd#", "cd", match_not_eow);
    cdWord.should_search_match("cd#", "cd", match_not_bow | match_not_eow);

    const test_regex anyWordA(&g_regexTester, R"(.\ba)");
    anyWordA.should_search_match("#a", "#a");
    anyWordA.should_search_match("#a", "#a", match_not_bow);
    anyWordA.should_search_match("#a", "#a", match_not_eow);
    anyWordA.should_search_match("#a", "#a", match_not_bow | match_not_eow);

    anyWordA.should_search_fail("aa");
    anyWordA.should_search_fail("aa", match_not_bow);
    anyWordA.should_search_fail("aa", match_not_eow);
    anyWordA.should_search_fail("aa", match_not_bow | match_not_eow);

    const test_regex aWordAny(&g_regexTester, R"(a\b.)");
    aWordAny.should_search_match("a#", "a#");
    aWordAny.should_search_match("a#", "a#", match_not_bow);
    aWordAny.should_search_match("a#", "a#", match_not_eow);
    aWordAny.should_search_match("a#", "a#", match_not_bow | match_not_eow);

    aWordAny.should_search_fail("aa");
    aWordAny.should_search_fail("aa", match_not_bow);
    aWordAny.should_search_fail("aa", match_not_eow);
    aWordAny.should_search_fail("aa", match_not_bow | match_not_eow);
}

void test_construction_from_nullptr_and_zero() {
    {
        regex re(nullptr, 0);
        assert(re.mark_count() == 0);
    }
    {
        wregex re(nullptr, 0);
        assert(re.mark_count() == 0);
    }
}

void test_gh_73() {
    // GH-73: LWG-2503 multiline option should be added to syntax_option_type
    for (syntax_option_type grammar : {basic, grep, extended, egrep, awk}) {
        for (syntax_option_type multiline_mode : {syntax_option_type{}, multiline}) {
            {
                test_regex a_anchored_on_both_sides(&g_regexTester, "^a$", grammar | multiline_mode);
                a_anchored_on_both_sides.should_search_match("a", "a");
                a_anchored_on_both_sides.should_search_fail("b\na");
                a_anchored_on_both_sides.should_search_fail("a\nb");
            }

            {
                test_regex a_anchored_front(&g_regexTester, "^a", grammar | multiline_mode);
                a_anchored_front.should_search_match("a", "a");
                a_anchored_front.should_search_match("a\n", "a");
                a_anchored_front.should_search_match("a\nb", "a");
                a_anchored_front.should_search_fail("b\na");
                a_anchored_front.should_search_fail("\na");
            }

            {
                test_regex a_anchored_back(&g_regexTester, "a$", grammar | multiline_mode);
                a_anchored_back.should_search_match("a", "a");
                a_anchored_back.should_search_match("\na", "a");
                a_anchored_back.should_search_match("b\na", "a");
                a_anchored_back.should_search_fail("a\nb");
                a_anchored_back.should_search_fail("a\n");
            }
        }
    }

    for (syntax_option_type grammar : {syntax_option_type{}, ECMAScript}) {
        {
            test_regex a_anchored_on_both_sides(&g_regexTester, "^a$", grammar);
            a_anchored_on_both_sides.should_search_match("a", "a");
            a_anchored_on_both_sides.should_search_fail("b\na");
            a_anchored_on_both_sides.should_search_fail("a\nb");
        }

        {
            test_regex a_anchored_front(&g_regexTester, "^a", grammar);
            a_anchored_front.should_search_match("a", "a");
            a_anchored_front.should_search_match("a\n", "a");
            a_anchored_front.should_search_match("a\nb", "a");
            a_anchored_front.should_search_fail("b\na");
            a_anchored_front.should_search_fail("\na");
        }

        {
            test_regex a_anchored_back(&g_regexTester, "a$", grammar);
            a_anchored_back.should_search_match("a", "a");
            a_anchored_back.should_search_match("\na", "a");
            a_anchored_back.should_search_match("b\na", "a");
            a_anchored_back.should_search_fail("a\nb");
            a_anchored_back.should_search_fail("a\n");
        }
    }

    for (syntax_option_type syntax : {multiline, ECMAScript | multiline}) {
        {
            test_regex a_anchored_on_both_sides(&g_regexTester, "^a$", syntax);
            a_anchored_on_both_sides.should_search_match("a", "a");
            a_anchored_on_both_sides.should_search_match("b\na", "a");
            a_anchored_on_both_sides.should_search_match("a\nb", "a");
            a_anchored_on_both_sides.should_search_fail("a\nb", match_not_bol);
            a_anchored_on_both_sides.should_search_fail("b\na", match_not_eol);
        }

        {
            test_regex a_anchored_front(&g_regexTester, "^a", syntax);
            a_anchored_front.should_search_match("a", "a");
            a_anchored_front.should_search_match("a\n", "a");
            a_anchored_front.should_search_match("a\nb", "a");
            a_anchored_front.should_search_match("b\na", "a");
            a_anchored_front.should_search_match("\na", "a");
            a_anchored_front.should_search_fail("a", match_not_bol);
            a_anchored_front.should_search_match("\na", "a", match_not_bol);
            a_anchored_front.should_search_match("b\na", "a", match_not_bol);
        }

        {
            test_regex a_anchored_back(&g_regexTester, "a$", syntax);
            a_anchored_back.should_search_match("a", "a");
            a_anchored_back.should_search_match("\na", "a");
            a_anchored_back.should_search_match("b\na", "a");
            a_anchored_back.should_search_match("a\nb", "a");
            a_anchored_back.should_search_match("a\n", "a");
            a_anchored_back.should_search_fail("a", match_not_eol);
            a_anchored_back.should_search_match("a\n", "a", match_not_eol);
            a_anchored_back.should_search_match("a\nb", "a", match_not_eol);
        }
    }
}

void test_gh_731() {
    // GH-731: <regex>: Incorrect behavior for capture groups
    // GH-996: regex_search behaves incorrectly when the regex contains R"(\[)"

    // Several bugs were fixed in ECMAScript (depth-first) and POSIX (leftmost-longest) matching rules.
    {
        const test_regex ecma_regex(&g_regexTester, R"((A+)\s*(B+)?\s*B*)", ECMAScript);
        ecma_regex.should_search_match_capture_groups("AAA BBB", "AAA BBB", match_default, {{0, 3}, {4, 7}});
    }
    for (syntax_option_type option : {extended, egrep, awk}) {
        const test_regex posix_regex(&g_regexTester, R"((A+)[[:space:]]*(B+)?[[:space:]]*B*)", option);
        posix_regex.should_search_match_capture_groups("AAA BBB", "AAA BBB", match_default, {{0, 3}, {4, 7}});
    }

    {
        const test_regex ecma_regex(&g_regexTester, ".*(cat|concatenate)", ECMAScript);
        ecma_regex.should_search_match_capture_groups("WXconcatenateYZ", "WXconcat", match_default, {{5, 8}});
    }
    for (syntax_option_type option : {extended, egrep, awk}) {
        const test_regex posix_regex(&g_regexTester, ".*(cat|concatenate)", option);
        posix_regex.should_search_match_capture_groups("WXconcatenateYZ", "WXconcatenate", match_default, {{2, 13}});
    }

    {
        const test_regex ecma_regex(&g_regexTester, "(aa|aabaac|ba|b|c)*", ECMAScript);
        ecma_regex.should_search_match_capture_groups("aabaac", "aaba", match_default, {{2, 4}});
    }
    for (syntax_option_type option : {extended, egrep, awk}) {
        const test_regex posix_regex(&g_regexTester, "(aa|aabaac|ba|b|c)*", option);
        posix_regex.should_search_match_capture_groups("aabaac", "aabaac", match_default, {{0, 6}});
    }

    {
        const test_regex ecma_regex(&g_regexTester, ".*(a|bacc|baccc)", ECMAScript);
        ecma_regex.should_search_match_capture_groups("ddbacccd", "ddba", match_default, {{3, 4}});
    }
    {
        const test_regex ecma_regex(&g_regexTester, ".*?(a|bacc|baccc)", ECMAScript);
        ecma_regex.should_search_match_capture_groups("ddbacccd", "ddbacc", match_default, {{2, 6}});
    }
    for (syntax_option_type option : {extended, egrep, awk}) {
        const test_regex posix_regex(&g_regexTester, ".*(a|bacc|baccc)", option);
        posix_regex.should_search_match_capture_groups("ddbacccd", "ddbaccc", match_default, {{2, 7}});
    }

    {
        const test_regex ecma_regex(&g_regexTester, R"(^[[:blank:]]*#([^\n]*\\[[:space:]]+)*[^\n]*)", ECMAScript);
        ecma_regex.should_search_match_capture_groups("#define some_symbol(x) \\  \r\n  cat();\\\r\n   printf(#x);",
            "#define some_symbol(x) \\  \r\n  cat();\\\r\n   printf(#x);", match_default, {{30, 42}});
    }
    {
        const test_regex awk_regex(&g_regexTester, R"(^[[:blank:]]*#([^\n]*\\[[:space:]]+)*[^\n]*)", awk);
        awk_regex.should_search_match_capture_groups("#define some_symbol(x) \\  \r\n  cat();\\\r\n   printf(#x);",
            "#define some_symbol(x) \\  \r\n  cat();\\\r\n   printf(#x);", match_default, {{28, 42}});
    }
    {
        const test_regex extended_regex(&g_regexTester, "^[[:blank:]]*#([^\n]*\\\\[[:space:]]+)*[^\n]*", extended);
        extended_regex.should_search_match_capture_groups("#define some_symbol(x) \\  \r\n  cat();\\\r\n   printf(#x);",
            "#define some_symbol(x) \\  \r\n  cat();\\\r\n   printf(#x);", match_default, {{28, 42}});
    }

    {
        const test_regex ecma_regex(&g_regexTester, "(ab*)*(ce|bbceef)", ECMAScript);
        ecma_regex.should_search_match_capture_groups("aababbbceef", "aababbbce", match_default, {{3, 7}, {7, 9}});
    }
    for (syntax_option_type option : {extended, egrep, awk}) {
        const test_regex posix_regex(&g_regexTester, "(ab*)*(ce|bbceef)", option);
        posix_regex.should_search_match_capture_groups("aababbbceef", "aababbbceef", match_default, {{3, 5}, {5, 11}});
    }

    {
        // GH-996 test case
        const test_regex ecma_regex(&g_regexTester, R"( *((<<)|(\[)|(.+)))", ECMAScript);
        ecma_regex.should_search_match_capture_groups(
            " [<</Category/Export>>]>>", " [", match_default, {{1, 2}, {-1, -1}, {1, 2}, {-1, -1}});
    }
}

void test_gh_992() {
    // GH-992 <regex> mishandles locale-based character classes outside of the char range
    {
        const test_wregex neg_w_regex(&g_regexTester, LR"(Y[\W]*Z)");
        neg_w_regex.should_search_match(L"xxxY      Zxxx", L"Y      Z");
        neg_w_regex.should_search_match(L"xxxY  \x2009   Zxxx", L"Y  \x2009   Z"); // U+2009 THIN SPACE
        neg_w_regex.should_search_fail(L"xxxY  \x0078   Zxxx"); // U+0078 LATIN SMALL LETTER X
        neg_w_regex.should_search_fail(L"xxxY  \x03C7   Zxxx"); // U+03C7 GREEK SMALL LETTER CHI
        neg_w_regex.should_search_fail(L"xxxY  3   Zxxx");
        neg_w_regex.should_search_fail(L"xxxY  \x0662   Zxxx"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
    {
        const test_wregex neg_s_regex(&g_regexTester, LR"(Y[\S]*Z)");
        neg_s_regex.should_search_match(L"xxxYxx\x0078xxxZxxx", L"Yxx\x0078xxxZ"); // U+0078 LATIN SMALL LETTER X
        neg_s_regex.should_search_match(L"xxxYxx\x03C7xxxZxxx", L"Yxx\x03C7xxxZ"); // U+03C7 GREEK SMALL LETTER CHI
        neg_s_regex.should_search_match(L"xxxYxx3xxxZxxx", L"Yxx3xxxZ");
        neg_s_regex.should_search_match(L"xxxYxx\x0662xxxZxxx", L"Yxx\x0662xxxZ"); // U+0662 ARABIC-INDIC DIGIT TWO
        neg_s_regex.should_search_fail(L"xxxYxx xxxZxxx");
        neg_s_regex.should_search_fail(L"xxxYxx\x2009xxxZxxx"); // U+2009 THIN SPACE
    }
    for (const wstring& pattern : {LR"(Y[\D]*Z)", LR"(Y[\W\D]*Z)"}) {
        const test_wregex neg_d_regex(&g_regexTester, pattern);
        neg_d_regex.should_search_match(L"xxxYxx\x0078xxxZxxx", L"Yxx\x0078xxxZ"); // U+0078 LATIN SMALL LETTER X
        neg_d_regex.should_search_match(L"xxxYxx\x03C7xxxZxxx", L"Yxx\x03C7xxxZ"); // U+03C7 GREEK SMALL LETTER CHI
        neg_d_regex.should_search_match(L"xxxYxx xxxZxxx", L"Yxx xxxZ");
        neg_d_regex.should_search_match(L"xxxYxx\x2009xxxZxxx", L"Yxx\x2009xxxZ"); // U+2009 THIN SPACE
        neg_d_regex.should_search_fail(L"xxxYxx3xxxZxxx");
        neg_d_regex.should_search_fail(L"xxxYxx\x0662xxxZxxx"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
    for (const wstring& pattern : {LR"(Y[\W\S]*Z)", LR"(Y[\S\D]*Z)", LR"(Y[\W\S\D]*Z)"}) {
        const test_wregex class_matches_all_regex(&g_regexTester, pattern);
        class_matches_all_regex.should_search_match(
            L"xxxYxx\x0078xxxZxxx", L"Yxx\x0078xxxZ"); // U+0078 LATIN SMALL LETTER X
        class_matches_all_regex.should_search_match(
            L"xxxYxx\x03C7xxxZxxx", L"Yxx\x03C7xxxZ"); // U+03C7 GREEK SMALL LETTER CHI
        class_matches_all_regex.should_search_match(L"xxxYxx xxxZxxx", L"Yxx xxxZ");
        class_matches_all_regex.should_search_match(L"xxxYxx\x2009xxxZxxx", L"Yxx\x2009xxxZ"); // U+2009 THIN SPACE
        class_matches_all_regex.should_search_match(L"xxxYxx3xxxZxxx", L"Yxx3xxxZ");
        class_matches_all_regex.should_search_match(
            L"xxxYxx\x0662xxxZxxx", L"Yxx\x0662xxxZ"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
    {
        const test_wregex neg_w_regex_skip(&g_regexTester, LR"([\W])");
        neg_w_regex_skip.should_search_match(L"xxxx\x2009xxxx", L"\x2009"); // U+2009 THIN SPACE
        neg_w_regex_skip.should_search_fail(L"xxxx\x03C7xxxx"); // U+03C7 GREEK SMALL LETTER CHI
        neg_w_regex_skip.should_search_fail(L"xxxx\x0662xxxx"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
    {
        const test_wregex neg_s_regex_skip(&g_regexTester, LR"([\S])");
        neg_s_regex_skip.should_search_match(L"  \x03C7  ", L"\x03C7"); // U+03C7 GREEK SMALL LETTER CHI
        neg_s_regex_skip.should_search_match(L"  \x0662  ", L"\x0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        neg_s_regex_skip.should_search_fail(L"  \x2009  "); // U+2009 THIN SPACE
    }
    {
        const test_wregex neg_d_regex_skip(&g_regexTester, LR"([\D])");
        neg_d_regex_skip.should_search_match(L"1623\x03C7"s + L"253", L"\x03C7"); // U+03C7 GREEK SMALL LETTER CHI
        neg_d_regex_skip.should_search_match(L"1623\x2009"s + L"253", L"\x2009"); // U+2009 THIN SPACE
        neg_d_regex_skip.should_search_fail(L"1623\x0662"s + L"253"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
    {
        const test_wregex double_negative_w(&g_regexTester, LR"([^\W])");
        double_negative_w.should_search_match(L"\x03C7", L"\x03C7"); // U+03C7 GREEK SMALL LETTER CHI
        double_negative_w.should_search_match(L"\x0662", L"\x0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        double_negative_w.should_search_fail(L"\x2009"); // U+2009 THIN SPACE
    }
    {
        const test_wregex double_negative_s(&g_regexTester, LR"([^\S])");
        double_negative_s.should_search_fail(L"\x03C7"); // U+03C7 GREEK SMALL LETTER CHI
        double_negative_s.should_search_fail(L"\x0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        double_negative_s.should_search_match(L"\x2009", L"\x2009"); // U+2009 THIN SPACE
    }
    {
        const test_wregex double_negative_d(&g_regexTester, LR"([^\D])");
        double_negative_d.should_search_fail(L"\x03C7"); // U+03C7 GREEK SMALL LETTER CHI
        double_negative_d.should_search_match(L"\x0662", L"\x0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        double_negative_d.should_search_fail(L"\x2009"); // U+2009 THIN SPACE
    }
    for (const wstring& pattern : {LR"([\w\W])", LR"([\s\S])", LR"([\d\D])"}) {
        const test_wregex omni_regex(&g_regexTester, pattern);
        omni_regex.should_search_match(L"\x03C7", L"\x03C7"); // U+03C7 GREEK SMALL LETTER CHI
        omni_regex.should_search_match(L"\x0662", L"\x0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        omni_regex.should_search_match(L"\x2009", L"\x2009"); // U+2009 THIN SPACE
    }
}

void test_gh_993() {
    // GH-993 regex::icase is not handled correctly for some input.
    {
        const wstring subject = L" Copyright";
        const test_wregex case_regex(&g_regexTester, LR"([a-z][a-z])", ECMAScript);
        const test_wregex icase_regex(&g_regexTester, LR"([a-z][a-z])", ECMAScript | icase);

        case_regex.should_search_match(subject, L"op");
        icase_regex.should_search_match(subject, L"Co");
    }

    {
        const wstring subject = L"blahZblah";
        const test_wregex Z_case_regex(&g_regexTester, LR"([Z])", ECMAScript);
        const test_wregex Z_icase_regex(&g_regexTester, LR"([Z])", ECMAScript | icase);
        const test_wregex z_case_regex(&g_regexTester, LR"([z])", ECMAScript);
        const test_wregex z_icase_regex(&g_regexTester, LR"([z])", ECMAScript | icase);

        Z_case_regex.should_search_match(subject, L"Z");
        Z_icase_regex.should_search_match(subject, L"Z");
        z_icase_regex.should_search_match(subject, L"Z");

        z_case_regex.should_search_fail(subject);
        z_case_regex.should_search_fail(subject, match_not_bow);
        z_case_regex.should_search_fail(subject, match_not_eow);
        z_case_regex.should_search_fail(subject, match_not_bow | match_not_eow);

        const wstring lowercase_subject = L"hungry_zombies";
        Z_case_regex.should_search_fail(lowercase_subject);
        Z_icase_regex.should_search_match(lowercase_subject, L"z");
        z_case_regex.should_search_match(lowercase_subject, L"z");
        z_icase_regex.should_search_match(lowercase_subject, L"z");
    }
}

void test_gh_997() {
    // GH-997: <regex>: Grouping within repetition causes regex stack error
    // GH-1528: <regex>: regex_match gets caught in recursive loop until stack overflow occurs
    g_regexTester.should_match(string(2000, 'a'), "(?:a)+");
    g_regexTester.should_match(string(2000, 'a'), "(?:a|bc)+");

    {
        test_wregex rgx(&g_regexTester, LR"(^http[s]?://([^.]+\.)*example\.com/.*$)", icase);

        rgx.should_search_match(L"https://www.example.com/meow", L"https://www.example.com/meow");

        rgx.should_search_fail(
            L"https://www.bogus.invalid/"
            L"123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-"
            L"123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-"
            L"123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-"
            L"123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-"
            L"123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456.89-123456789-123456789."
            L"123456789-12345678.-123456789-123456789-1.3456789-123456789-123456789-123456789-123456789-123456789-"
            L"123456789-123456789-123456789-123456789-123456789-123456789-123456789-123456789-1234");
    }
}

void test_gh_4995() {
    // GH-4995: R"([\d-e])" should be rejected
    g_regexTester.should_throw(R"([\d-e])", error_range);
    g_regexTester.should_throw(R"([e-\d])", error_range);
    g_regexTester.should_throw(R"([\w-\d])", error_range);
    g_regexTester.should_throw("[[:digit:]-e]", error_range);
    g_regexTester.should_throw("[e-[:digit:]]", error_range);
    g_regexTester.should_throw("[[:alpha:]-[:digit:]]", error_range);
#ifndef _M_CEE_PURE
    g_regexTester.should_throw("[[=a=]-e]", error_range, ECMAScript | regex::collate);
    g_regexTester.should_throw("[e-[=a=]]", error_range, ECMAScript | regex::collate);
    g_regexTester.should_throw("[[=a=]-[=b=]]", error_range, ECMAScript | regex::collate);
#endif // ^^^ !defined(_M_CEE_PURE) ^^^

    // Test valid cases:
    g_regexTester.should_not_match("b", R"([\d-])");
    g_regexTester.should_match("5", R"([\d-])");
    g_regexTester.should_match("-", R"([\d-])");

    g_regexTester.should_not_match("b", R"([-\d])");
    g_regexTester.should_match("5", R"([-\d])");
    g_regexTester.should_match("-", R"([-\d])");

    g_regexTester.should_match("b", R"([a-c\d])");
    g_regexTester.should_match("5", R"([a-c\d])");
    g_regexTester.should_not_match("-", R"([a-c\d])");

    g_regexTester.should_match("b", R"([\da-c])");
    g_regexTester.should_match("5", R"([\da-c])");
    g_regexTester.should_not_match("-", R"([\da-c])");
}

void test_gh_5058() {
    // GH-5058 "<regex>: Small cleanups" changed some default constructors to be defaulted.
    // Verify that <regex> types are still const-default-constructible (N4993 [dcl.init.general]/8).
    {
        const regex r;
        assert(!regex_match("cats", r));
    }
    {
        const csub_match csm;
        assert(!csm.matched);
        assert(csm.first == nullptr);
        assert(csm.second == nullptr);
    }
    {
        const ssub_match ssm;
        assert(!ssm.matched);
        assert(ssm.first == string::const_iterator{});
        assert(ssm.second == string::const_iterator{});
    }
    {
        const cmatch cmr;
        assert(!cmr.ready());
        assert(cmr.size() == 0);
    }
    {
        const smatch smr;
        assert(!smr.ready());
        assert(smr.size() == 0);
    }
    {
        const cregex_iterator cri;
        assert(cri == cregex_iterator{});
    }
    {
        const sregex_iterator sri;
        assert(sri == sregex_iterator{});
    }
    {
        const cregex_token_iterator crti;
        assert(crti == cregex_token_iterator{});
    }
    {
        const sregex_token_iterator srti;
        assert(srti == sregex_token_iterator{});
    }
}

void test_gh_5160() {
    // GH-5160 fixed mishandled negated character class escapes
    // outside character class definitions
    {
        const test_wregex neg_w_regex(&g_regexTester, LR"(Y\W*Z)");
        neg_w_regex.should_search_match(L"xxxY      Zxxx", L"Y      Z");
        neg_w_regex.should_search_match(L"xxxY  \x2009   Zxxx", L"Y  \x2009   Z"); // U+2009 THIN SPACE
        neg_w_regex.should_search_fail(L"xxxY  \x0078   Zxxx"); // U+0078 LATIN SMALL LETTER X
        neg_w_regex.should_search_fail(L"xxxY  \x03C7   Zxxx"); // U+03C7 GREEK SMALL LETTER CHI
        neg_w_regex.should_search_fail(L"xxxY  3   Zxxx");
        neg_w_regex.should_search_fail(L"xxxY  \x0662   Zxxx"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
    {
        const test_wregex neg_s_regex(&g_regexTester, LR"(Y\S*Z)");
        neg_s_regex.should_search_match(L"xxxYxx\x0078xxxZxxx", L"Yxx\x0078xxxZ"); // U+0078 LATIN SMALL LETTER X
        neg_s_regex.should_search_match(L"xxxYxx\x03C7xxxZxxx", L"Yxx\x03C7xxxZ"); // U+03C7 GREEK SMALL LETTER CHI
        neg_s_regex.should_search_match(L"xxxYxx3xxxZxxx", L"Yxx3xxxZ");
        neg_s_regex.should_search_match(L"xxxYxx\x0662xxxZxxx", L"Yxx\x0662xxxZ"); // U+0662 ARABIC-INDIC DIGIT TWO
        neg_s_regex.should_search_fail(L"xxxYxx xxxZxxx");
        neg_s_regex.should_search_fail(L"xxxYxx\x2009xxxZxxx"); // U+2009 THIN SPACE
    }
    {
        const test_wregex neg_d_regex(&g_regexTester, LR"(Y\D*Z)");
        neg_d_regex.should_search_match(L"xxxYxx\x0078xxxZxxx", L"Yxx\x0078xxxZ"); // U+0078 LATIN SMALL LETTER X
        neg_d_regex.should_search_match(L"xxxYxx\x03C7xxxZxxx", L"Yxx\x03C7xxxZ"); // U+03C7 GREEK SMALL LETTER CHI
        neg_d_regex.should_search_match(L"xxxYxx xxxZxxx", L"Yxx xxxZ");
        neg_d_regex.should_search_match(L"xxxYxx\x2009xxxZxxx", L"Yxx\x2009xxxZ"); // U+2009 THIN SPACE
        neg_d_regex.should_search_fail(L"xxxYxx3xxxZxxx");
        neg_d_regex.should_search_fail(L"xxxYxx\x0662xxxZxxx"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
    {
        const test_wregex neg_w_regex_skip(&g_regexTester, LR"(\W)");
        neg_w_regex_skip.should_search_match(L"xxxx\x2009xxxx", L"\x2009"); // U+2009 THIN SPACE
        neg_w_regex_skip.should_search_fail(L"xxxx\x03C7xxxx"); // U+03C7 GREEK SMALL LETTER CHI
        neg_w_regex_skip.should_search_fail(L"xxxx\x0662xxxx"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
    {
        const test_wregex neg_s_regex_skip(&g_regexTester, LR"(\S)");
        neg_s_regex_skip.should_search_match(L"  \x03C7  ", L"\x03C7"); // U+03C7 GREEK SMALL LETTER CHI
        neg_s_regex_skip.should_search_match(L"  \x0662  ", L"\x0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        neg_s_regex_skip.should_search_fail(L"  \x2009  "); // U+2009 THIN SPACE
    }
    {
        const test_wregex neg_d_regex_skip(&g_regexTester, LR"(\D)");
        neg_d_regex_skip.should_search_match(L"1623\x03C7"s + L"253", L"\x03C7"); // U+03C7 GREEK SMALL LETTER CHI
        neg_d_regex_skip.should_search_match(L"1623\x2009"s + L"253", L"\x2009"); // U+2009 THIN SPACE
        neg_d_regex_skip.should_search_fail(L"1623\x0662"s + L"253"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
}

void test_gh_5165_syntax_option(const syntax_option_type basic_or_grep) {
    g_regexTester.should_not_match("yx", "y[^x]", basic_or_grep);
    g_regexTester.should_match("yz", "y[^x]", basic_or_grep);
    g_regexTester.should_match("y^", "y[^x]", basic_or_grep);

    g_regexTester.should_match("yx", "y[x^]", basic_or_grep);
    g_regexTester.should_not_match("yz", "y[x^]", basic_or_grep);
    g_regexTester.should_match("y^", "y[x^]", basic_or_grep);

    g_regexTester.should_not_match("yx", "y[^x^]", basic_or_grep);
    g_regexTester.should_match("yz", "y[^x^]", basic_or_grep);
    g_regexTester.should_not_match("y^", "y[^x^]", basic_or_grep);

    {
        const test_regex no_anchor(&g_regexTester, "meo[wW]", basic_or_grep);
        no_anchor.should_search_match("meow_machine", "meow");
        no_anchor.should_search_match("homeowner", "meow");
    }
    {
        const test_regex beginning_anchor(&g_regexTester, "^meo[wW]", basic_or_grep);
        beginning_anchor.should_search_match("meow_machine", "meow");
        beginning_anchor.should_search_fail("homeowner");
    }
    {
        const test_regex middle_anchor(&g_regexTester, "me^o[wW]", basic_or_grep);
        middle_anchor.should_search_fail("meow_machine");
        middle_anchor.should_search_fail("homeowner");
        middle_anchor.should_search_match("home^owner", "me^ow");
    }
    {
        const test_regex double_carets(&g_regexTester, "^^meo[wW]", basic_or_grep);
        double_carets.should_search_fail("meow_machine");
        double_carets.should_search_fail("homeowner");
        double_carets.should_search_match("^meow_machine", "^meow");
        double_carets.should_search_fail("^^meow_machine");
        double_carets.should_search_fail("ho^meowner");
        double_carets.should_search_fail("ho^^meowner");
    }

    g_regexTester.should_not_match("me^ow", R"(me\(^o[wW]\))", basic_or_grep);
    g_regexTester.should_not_match("meow", R"(me\(^o[wW]\))", basic_or_grep);

    {
        const test_regex firstgroup_anchor(&g_regexTester, R"(\(^meo[wW]\))", basic_or_grep);
        firstgroup_anchor.should_search_match("meow_machine", "meow");
        firstgroup_anchor.should_search_fail("^meow_machine");
        firstgroup_anchor.should_search_fail("homeowner");
        firstgroup_anchor.should_search_fail("ho^meowner");
    }
    {
        const test_regex prefixedgroup_anchor(&g_regexTester, R"(.*\(^meo[wW]\))", basic_or_grep);
        prefixedgroup_anchor.should_search_match("meow_machine", "meow");
        prefixedgroup_anchor.should_search_fail("^meow_machine");
        prefixedgroup_anchor.should_search_fail("homeowner");
        prefixedgroup_anchor.should_search_fail("ho^meowner");
    }
    {
        const test_regex secondgroup_anchor(&g_regexTester, R"(\(.*\)\(^meo[wW]\))", basic_or_grep);
        secondgroup_anchor.should_search_match("meow_machine", "meow");
        secondgroup_anchor.should_search_fail("^meow_machine");
        secondgroup_anchor.should_search_fail("homeowner");
        secondgroup_anchor.should_search_fail("ho^meowner");
    }
    {
        const test_regex nested_anchor(&g_regexTester, R"(.*\(^\(^meo[wW]\)\))", basic_or_grep);
        nested_anchor.should_search_match("meow_machine", "meow");
        nested_anchor.should_search_fail("^meow_machine");
        nested_anchor.should_search_fail("^^meow_machine");
        nested_anchor.should_search_fail("homeowner");
        nested_anchor.should_search_fail("ho^meowner");
        nested_anchor.should_search_fail("ho^^meowner");
    }
    {
        const test_regex double_carets(&g_regexTester, R"(.*\(^^meo[wW]\))", basic_or_grep);
        double_carets.should_search_fail("meow_machine");
        double_carets.should_search_match("^meow_machine", "^meow");
        double_carets.should_search_fail("^^meow_machine");
        double_carets.should_search_fail("homeowner");
        double_carets.should_search_fail("ho^meowner");
        double_carets.should_search_fail("ho^^meowner");
    }

    // Validate correct handling of star at the
    // beginning of an expression (with or without optional caret).
    g_regexTester.should_match("*", "*", basic_or_grep);
    g_regexTester.should_not_match("**", "*", basic_or_grep);
    g_regexTester.should_match("****", "**", basic_or_grep);
    g_regexTester.should_throw("***", error_badrepeat, basic_or_grep);

    g_regexTester.should_match("*", "^*", basic_or_grep);
    g_regexTester.should_not_match("**", "^*", basic_or_grep);
    g_regexTester.should_not_match("^*", "^*", basic_or_grep);
    g_regexTester.should_match("****", "^**", basic_or_grep);
    g_regexTester.should_throw("^***", error_badrepeat, basic_or_grep);

    g_regexTester.should_match("*aa", "*a*", basic_or_grep);
    g_regexTester.should_match("*a", "*a*", basic_or_grep);
    g_regexTester.should_not_match("aa", "*a*", basic_or_grep);
    g_regexTester.should_not_match("*a*", "*a*", basic_or_grep);

    g_regexTester.should_match("*aa", "^*a*", basic_or_grep);
    g_regexTester.should_not_match("aa", "^*a*", basic_or_grep);
    g_regexTester.should_not_match("*a*", "^*a*", basic_or_grep);
    g_regexTester.should_not_match("^*a", "^*a*", basic_or_grep);
    g_regexTester.should_not_match("^*aa", "^*a*", basic_or_grep);
    g_regexTester.should_not_match("^*a*", "^*a*", basic_or_grep);

    g_regexTester.should_match("*", R"(\(*\))", basic_or_grep);
    g_regexTester.should_not_match("**", R"(\(*\))", basic_or_grep);
    g_regexTester.should_match("****", R"(\(**\))", basic_or_grep);
    g_regexTester.should_throw(R"(\(***\))", error_badrepeat, basic_or_grep);

    g_regexTester.should_match("*", R"(\(^*\))", basic_or_grep);
    g_regexTester.should_not_match("**", R"(\(^*\))", basic_or_grep);
    g_regexTester.should_not_match("^*", R"(\(^*\))", basic_or_grep);
    g_regexTester.should_match("***", R"(\(^**\))", basic_or_grep);
    g_regexTester.should_throw(R"(\(^***\))", error_badrepeat, basic_or_grep);

    g_regexTester.should_match("*aa", R"(\(*a*\))", basic_or_grep);
    g_regexTester.should_match("*a", R"(\(*a*\))", basic_or_grep);
    g_regexTester.should_not_match("aa", R"(\(*a*\))", basic_or_grep);
    g_regexTester.should_not_match("*a*", R"(\(*a*\))", basic_or_grep);

    g_regexTester.should_match("*aa", R"(\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("aa", R"(\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("*a*", R"(\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("^*a", R"(\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("^*aa", R"(\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("^*a*", R"(\(^*a*\))", basic_or_grep);

    g_regexTester.should_match("*", R"(.*\(^*\))", basic_or_grep);
    g_regexTester.should_not_match("**", R"(.*\(^*\))", basic_or_grep);
    g_regexTester.should_not_match("^*", R"(.*\(^*\))", basic_or_grep);
    g_regexTester.should_match("***", R"(.*\(^**\))", basic_or_grep);
    g_regexTester.should_throw(R"(.*\(^***\))", error_badrepeat, basic_or_grep);

    g_regexTester.should_match("*aa", R"(.*\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("aa", R"(.*\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("*a*", R"(.*\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("^*a", R"(.*\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("^*aa", R"(.*\(^*a*\))", basic_or_grep);
    g_regexTester.should_not_match("^*a*", R"(.*\(^*a*\))", basic_or_grep);

    // Validate that there is no special behavior near bars,
    // as they are alternation operators in regex modes other than basic or grep.
    {
        const test_regex middle_bar(&g_regexTester, "^a|a", basic_or_grep);
        middle_bar.should_search_match("a|a", "a|a");
        middle_bar.should_search_fail("^a|a");
        middle_bar.should_search_fail("ba|a");
        middle_bar.should_search_fail("a");
    }
    {
        const test_regex group_middle_bar(&g_regexTester, R"(^\(a|a\))", basic_or_grep);
        group_middle_bar.should_search_match("a|a", "a|a");
        group_middle_bar.should_search_fail("^a|a");
        group_middle_bar.should_search_fail("ba|a");
        group_middle_bar.should_search_fail("a");
    }
    {
        const test_regex middle_bar_with_caret(&g_regexTester, "^a|^b", basic_or_grep);
        middle_bar_with_caret.should_search_match("a|^b", "a|^b");
        middle_bar_with_caret.should_search_fail("a|b");
        middle_bar_with_caret.should_search_fail("^a|^b");
        middle_bar_with_caret.should_search_fail("ca|^b");
        middle_bar_with_caret.should_search_fail("a");
        middle_bar_with_caret.should_search_fail("b");
    }
    {
        const test_regex group_middle_bar_with_caret(&g_regexTester, R"(^\(a|^b\))", basic_or_grep);
        group_middle_bar_with_caret.should_search_match("a|^b", "a|^b");
        group_middle_bar_with_caret.should_search_fail("a|b");
        group_middle_bar_with_caret.should_search_fail("^a|^b");
        group_middle_bar_with_caret.should_search_fail("ca|^b");
        group_middle_bar_with_caret.should_search_fail("a");
        group_middle_bar_with_caret.should_search_fail("b");
    }

    g_regexTester.should_match("ab", "a|*b", basic_or_grep);
    g_regexTester.should_match("a||b", "a|*b", basic_or_grep);
    g_regexTester.should_not_match("a|*b", "a|*b", basic_or_grep);
    g_regexTester.should_throw("a|**b", error_badrepeat, basic_or_grep);

    g_regexTester.should_match("ab", "^a|*b", basic_or_grep);
    g_regexTester.should_match("a||b", "^a|*b", basic_or_grep);
    g_regexTester.should_not_match("a|*b", "^a|*b", basic_or_grep);
    g_regexTester.should_throw("^a|**b", error_badrepeat, basic_or_grep);

    g_regexTester.should_match("a|b", "^a|^*b", basic_or_grep);
    g_regexTester.should_match("a|^^b", "^a|^*b", basic_or_grep);
    g_regexTester.should_not_match("a|*b", "^a|^*b", basic_or_grep);
    g_regexTester.should_not_match("a|^*b", "^a|^*b", basic_or_grep);
    g_regexTester.should_throw("^a|^**b", error_badrepeat, basic_or_grep);
}

void test_gh_5165_basic() {
    // test cases specific for basic regular expressions
    {
        const test_regex middle_nl(&g_regexTester, "^a\na", basic);
        middle_nl.should_search_match("a\na", "a\na");
        middle_nl.should_search_fail("^a\na");
        middle_nl.should_search_fail("ba\na");
        middle_nl.should_search_fail("a");
    }
    {
        const test_regex group_middle_nl(&g_regexTester, "^\\(a\na\\)", basic);
        group_middle_nl.should_search_match("a\na", "a\na");
        group_middle_nl.should_search_fail("^a\na");
        group_middle_nl.should_search_fail("ba\na");
        group_middle_nl.should_search_fail("a");
    }
    {
        const test_regex middle_nl_with_caret(&g_regexTester, "^a\n^b", basic);
        middle_nl_with_caret.should_search_match("a\n^b", "a\n^b");
        middle_nl_with_caret.should_search_fail("a\nb");
        middle_nl_with_caret.should_search_fail("^a\n^b");
        middle_nl_with_caret.should_search_fail("ca\n^b");
        middle_nl_with_caret.should_search_fail("a");
        middle_nl_with_caret.should_search_fail("b");
    }
    {
        const test_regex group_middle_nl_with_caret(&g_regexTester, "^\\(a\n^b\\)", basic);
        group_middle_nl_with_caret.should_search_match("a\n^b", "a\n^b");
        group_middle_nl_with_caret.should_search_fail("a\nb");
        group_middle_nl_with_caret.should_search_fail("^a\n^b");
        group_middle_nl_with_caret.should_search_fail("ca\n^b");
        group_middle_nl_with_caret.should_search_fail("a");
        group_middle_nl_with_caret.should_search_fail("b");
    }

    g_regexTester.should_match("ab", "a\n*b", basic);
    g_regexTester.should_match("a\n\nb", "a\n*b", basic);
    g_regexTester.should_not_match("a\n*b", "a\n*b", basic);
    g_regexTester.should_match("a\n\nb", "^a\n*b", basic);
    g_regexTester.should_throw("^a\n**b", error_badrepeat, basic);

    g_regexTester.should_match("a\nb", "^a\n^*b", basic);
    g_regexTester.should_match("a\n^^b", "^a\n^*b", basic);
    g_regexTester.should_not_match("a\n*b", "^a\n^*b", basic);
    g_regexTester.should_not_match("a\n^*b", "^a\n^*b", basic);
    g_regexTester.should_throw("^a\n^**b", error_badrepeat, basic);
}

void test_gh_5165_grep() {
    // test cases specific for grep mode
    {
        const test_regex middle_nl(&g_regexTester, "^a\na", grep);
        middle_nl.should_search_match("a\na", "a");
        middle_nl.should_search_match("^a\na", "a");
        middle_nl.should_search_match("ba\na", "a");
        middle_nl.should_search_match("a", "a");
        middle_nl.should_search_fail("b");
    }
    {
        // This regular expression is not accepted by POSIX grep, but currently the regex parser does not reject it.
        // If the parser is changed to reject it, adjust this test case.
        const test_regex group_middle_nl(&g_regexTester, "^\\(a\na\\)", grep);
        group_middle_nl.should_search_match("a\na", "a\na");
        group_middle_nl.should_search_fail("^a\na");
        group_middle_nl.should_search_fail("ba\na");
        group_middle_nl.should_search_fail("a");
    }
    {
        const test_regex middle_nl_with_caret(&g_regexTester, "^a\n^b", grep);
        middle_nl_with_caret.should_search_match("a\n^b", "a");
        middle_nl_with_caret.should_search_match("a\nb", "a");
        middle_nl_with_caret.should_search_match("ab", "a");
        middle_nl_with_caret.should_search_match("a", "a");
        middle_nl_with_caret.should_search_match("b", "b");
        middle_nl_with_caret.should_search_match("ba", "b");
        middle_nl_with_caret.should_search_fail("^a");
        middle_nl_with_caret.should_search_fail("ca");
        middle_nl_with_caret.should_search_fail("^b");
        middle_nl_with_caret.should_search_fail("cb");
    }
    {
        // This regular expression is not accepted by POSIX grep, but currently the regex parser does not reject it.
        // If the parser is changed to reject it, adjust this test case.
        const test_regex group_middle_nl_with_caret(&g_regexTester, "^\\(a\n^b\\)", grep);
        group_middle_nl_with_caret.should_search_match("a\n^b", "a\n^b");
        group_middle_nl_with_caret.should_search_fail("a\nb");
        group_middle_nl_with_caret.should_search_fail("^a\n^b");
        group_middle_nl_with_caret.should_search_fail("ca\n^b");
        group_middle_nl_with_caret.should_search_fail("a");
        group_middle_nl_with_caret.should_search_fail("b");
    }

    g_regexTester.should_not_match("ab", "a\n*b", grep);
    g_regexTester.should_not_match("a\n\nb", "a\n*b", grep);
    g_regexTester.should_not_match("a\n*b", "a\n*b", grep);
    g_regexTester.should_match("a", "a\n*b", grep);
    g_regexTester.should_match("*b", "a\n*b", grep);
    g_regexTester.should_match("a", "a\n**b", grep);
    g_regexTester.should_match("***b", "a\n**b", grep);

    g_regexTester.should_not_match("ab", "^a\n*b", grep);
    g_regexTester.should_not_match("a\n\nb", "^a\n*b", grep);
    g_regexTester.should_not_match("a\n*b", "^a\n*b", grep);
    g_regexTester.should_match("a", "^a\n*b", grep);
    g_regexTester.should_match("*b", "^a\n*b", grep);
    g_regexTester.should_match("a", "^a\n**b", grep);
    g_regexTester.should_match("****b", "^a\n**b", grep);

    g_regexTester.should_not_match("a\nb", "^a\n^*b", grep);
    g_regexTester.should_not_match("a\n^^b", "^a\n^*b", grep);
    g_regexTester.should_not_match("a\n*b", "^a\n^*b", grep);
    g_regexTester.should_not_match("a\n^*b", "^a\n^*b", grep);
    g_regexTester.should_not_match("^*b", "^a\n^*b", grep);
    g_regexTester.should_match("a", "^a\n^*b", grep);
    g_regexTester.should_match("*b", "^a\n^*b", grep);
    g_regexTester.should_not_match("**b", "^a\n^*b", grep);
    g_regexTester.should_match("a", "^a\n^**b", grep);
    g_regexTester.should_match("****b", "^a\n^**b", grep);
}

void test_gh_5165() {
    // GH-5165: Revise caret parsing in basic and grep mode
    test_gh_5165_syntax_option(basic);
    test_gh_5165_syntax_option(grep);

    test_gh_5165_basic();
    test_gh_5165_grep();
}

void test_gh_5167() {
    // GH-5167: Limit backreference parsing to single digit for basic regular expressions
    g_regexTester.should_match("abab0", R"(\(ab*\)\10)", basic);
    g_regexTester.should_match("abab0", R"(\(ab*\)\10)", grep);
    g_regexTester.should_match("abbcdccdc5abb8", R"(\(ab*\)\([cd]*\)\25\18)", basic);
    g_regexTester.should_match("abbcdccdc5abb8", R"(\(ab*\)\([cd]*\)\25\18)", grep);
    g_regexTester.should_not_match("abbcdccdc5abb8", R"(\(ab*\)\([cd]*\)\15\28)", basic);
    g_regexTester.should_not_match("abbcdccdc5abb8", R"(\(ab*\)\([cd]*\)\15\28)", grep);
    g_regexTester.should_throw(R"(abc\1d)", error_backref, basic);
    g_regexTester.should_throw(R"(abc\1d)", error_backref, grep);
    g_regexTester.should_throw(R"(abc\10)", error_backref, basic);
    g_regexTester.should_throw(R"(abc\10)", error_backref, grep);
}

void test_gh_5192() {
    // GH-5192: Correct characters not matched by special character dot
    for (const syntax_option_type option : {
             regex_constants::basic,
             regex_constants::extended,
             regex_constants::awk,
             regex_constants::grep,
             regex_constants::egrep,
         }) {
        const test_regex caretDotStar(&g_regexTester, "^.*", option);
        caretDotStar.should_search_match("abc\nd\re\0f"s, "abc\nd\re"s);
        caretDotStar.should_search_match("abcd\re\ngh\0i"s, "abcd\re\ngh"s);

        const test_wregex wCaretDotStar(&g_regexTester, L"^.*", option);
        wCaretDotStar.should_search_match(L"abc\nd\re\0f"s, L"abc\nd\re"s);
        wCaretDotStar.should_search_match(L"abcd\re\ngh\0i"s, L"abcd\re\ngh"s);
        wCaretDotStar.should_search_match(L"abc\u2028d\ne\0f"s, L"abc\u2028d\ne"s); // U+2028 LINE SEPARATOR
        wCaretDotStar.should_search_match(L"abc\u2029d\ne\0f"s, L"abc\u2029d\ne"s); // U+2029 PARAGRAPH SEPARATOR
    }

    for (const syntax_option_type option : {
             regex_constants::ECMAScript,
             syntax_option_type(),
         }) {
        const test_regex caretDotStar(&g_regexTester, "^.*", option);
        caretDotStar.should_search_match("ab\0c\nd\re\0f"s, "ab\0c"s);
        caretDotStar.should_search_match("ab\0cd\re\ngh\0i"s, "ab\0cd"s);

        const test_wregex wCaretDotStar(&g_regexTester, L"^.*", option);
        wCaretDotStar.should_search_match(L"abc\0\nd\re\0f"s, L"abc\0"s);
        wCaretDotStar.should_search_match(L"ab\0cd\re\ngh\0i"s, L"ab\0cd"s);
        wCaretDotStar.should_search_match(L"ab\0c\u2028d\ne\0f"s, L"ab\0c"s); // U+2028 LINE SEPARATOR
        wCaretDotStar.should_search_match(L"a\0bc\u2029d\ne\0f"s, L"a\0bc"s); // U+2029 PARAGRAPH SEPARATOR
    }
}

void test_gh_5214() {
    // GH-5214 makes negated character class escapes not match characters not included in the negated character class
    {
        const test_wregex neg_word_regex(&g_regexTester, LR"([\W])");
        neg_word_regex.should_search_fail(L"\u0100"); // U+0100 LATIN CAPITAL LETTER A WITH MACRON
    }

    {
        const test_wregex neg_space_regex(&g_regexTester, LR"([\S])");
        neg_space_regex.should_search_fail(L"\u2028"); // U+2028 LINE SEPARATOR
    }

    {
        const test_wregex neg_digit_regex(&g_regexTester, LR"([\D])");
        neg_digit_regex.should_search_fail(L"\u0662"); // U+0662 ARABIC-INDIC DIGIT TWO
    }
}

void test_gh_5243() {
    // GH-5243: <regex>: wregex with regular expression [\w\s] fails to match some spaces
    for (wstring pattern : {LR"([\w])", LR"([\w\w])"}) {
        const test_wregex word_regex(&g_regexTester, pattern);
        word_regex.should_search_match(L"a", L"a");
        word_regex.should_search_match(L"2", L"2");
        word_regex.should_search_match(L"_", L"_");
        word_regex.should_search_match(L"\u00e4", L"\u00e4"); // U+00E4 LATIN SMALL LETTER A WITH DIAERESIS
        word_regex.should_search_match(L"\u0662", L"\u0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        word_regex.should_search_fail(L" ");
        word_regex.should_search_fail(L"\u2028"); // U+2028 LINE SEPARATOR
        word_regex.should_search_fail(L".");
        word_regex.should_search_fail(L"-");
        word_regex.should_search_fail(L"\u203d"); // U+203D INTERROBANG
    }
    {
        const test_wregex space_regex(&g_regexTester, LR"([\s])");
        space_regex.should_search_fail(L"a");
        space_regex.should_search_fail(L"2");
        space_regex.should_search_fail(L"_");
        space_regex.should_search_fail(L"\u00e4"); // U+00E4 LATIN SMALL LETTER A WITH DIAERESIS
        space_regex.should_search_fail(L"\u0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        space_regex.should_search_match(L" ", L" ");
        space_regex.should_search_match(L"\u2028", L"\u2028"); // U+2028 LINE SEPARATOR
        space_regex.should_search_fail(L".");
        space_regex.should_search_fail(L"-");
        space_regex.should_search_fail(L"\u203d"); // U+203D INTERROBANG
    }
    for (wstring pattern : {LR"([\w\s])", LR"([\s\w])"}) {
        const test_wregex word_or_space_regex(&g_regexTester, pattern);
        word_or_space_regex.should_search_match(L"a", L"a");
        word_or_space_regex.should_search_match(L"2", L"2");
        word_or_space_regex.should_search_match(L"_", L"_");
        word_or_space_regex.should_search_match(L"\u00e4", L"\u00e4"); // U+00E4 LATIN SMALL LETTER A WITH DIAERESIS
        word_or_space_regex.should_search_match(L"\u0662", L"\u0662"); // U+0662 ARABIC-INDIC DIGIT TWO
        word_or_space_regex.should_search_match(L" ", L" ");
        word_or_space_regex.should_search_match(L"\u2028", L"\u2028"); // U+2028 LINE SEPARATOR
        word_or_space_regex.should_search_fail(L".");
        word_or_space_regex.should_search_fail(L"-");
        word_or_space_regex.should_search_fail(L"\u203d"); // U+203D INTERROBANG
    }
}


void test_gh_5245() {
    // GH-5245: <regex>: Successful negative lookahead assertions
    // sometimes mistakenly assign matches to capture groups
    {
        test_regex neg_assert(&g_regexTester, "^(?!(a)b)..$");
        neg_assert.should_search_fail("ab"); // rejected by the negative assertion
        neg_assert.should_search_match_capture_groups("ac", "ac", match_default, {{-1, -1}}); // test the fix
        neg_assert.should_search_match_capture_groups("cb", "cb", match_default, {{-1, -1}}); // never captures

        // These 3-character and 4-character tests verify that after a lookahead assertion, we reset the position:
        neg_assert.should_search_fail("abb");
        neg_assert.should_search_fail("acc");
        neg_assert.should_search_fail("cbb");
        neg_assert.should_search_fail("abab");
        neg_assert.should_search_fail("abcc");
        neg_assert.should_search_fail("accc");
    }

    {
        test_regex pos_assert(&g_regexTester, "^(?=(a)b)..$");
        pos_assert.should_search_match_capture_groups("ab", "ab", match_default, {{0, 1}}); // capture group retained
        pos_assert.should_search_fail("ac"); // rejected by the positive assertion midway through
        pos_assert.should_search_fail("cb"); // rejected by the positive assertion immediately

        // These 3-character and 4-character tests verify that after a lookahead assertion, we reset the position:
        pos_assert.should_search_fail("abb");
        pos_assert.should_search_fail("acc");
        pos_assert.should_search_fail("cbb");
        pos_assert.should_search_fail("abab");
        pos_assert.should_search_fail("abcc");
        pos_assert.should_search_fail("accc");
    }
}

void test_gh_5253() {
    // GH-5253 cleaned up parsing logic for quantifiers that were applied to single characters
    g_regexTester.should_match("abbb", "ab*");
    g_regexTester.should_not_match("abab", "ab*");
    g_regexTester.should_match("abbb", "(a)b*");
    g_regexTester.should_not_match("abab", "(a)b*");
    g_regexTester.should_match("abbb", "a(b)*");
    g_regexTester.should_not_match("abab", "a(b)*");
    g_regexTester.should_match("abbb", "(a)(b)*");
    g_regexTester.should_not_match("abab", "(a)(b)*");
    g_regexTester.should_not_match("abbb", "(ab)*");
    g_regexTester.should_match("abab", "(ab)*");
    g_regexTester.should_not_match("abbb", "(?:ab)*");
    g_regexTester.should_match("abab", "(?:ab)*");
    g_regexTester.should_match("aaaa", "a*");
    g_regexTester.should_not_match("b", "a*");
    g_regexTester.should_match("", "()*");
    g_regexTester.should_not_match("a", "()*");
}

void test_gh_5362_syntax_option(const syntax_option_type basic_or_grep) {
    {
        const test_regex ending_anchor(&g_regexTester, "meo[wW]$", basic_or_grep);
        ending_anchor.should_search_match("kitten_meow", "meow");
        ending_anchor.should_search_fail("homeowner");
    }
    {
        const test_regex middle_anchor(&g_regexTester, "me$o[wW]", basic_or_grep);
        middle_anchor.should_search_fail("kitten_meow");
        middle_anchor.should_search_fail("homeowner");
        middle_anchor.should_search_match("home$owner", "me$ow");
    }
    {
        const test_regex double_dollars(&g_regexTester, "meo[wW]$$", basic_or_grep);
        double_dollars.should_search_fail("kitten_meow");
        double_dollars.should_search_fail("homeowner");
        double_dollars.should_search_match("kitten_meow$", "meow$");
        double_dollars.should_search_fail("kitten_meow$$");
        double_dollars.should_search_fail("homeow$ner");
        double_dollars.should_search_fail("homeow$$ner");
    }

    g_regexTester.should_not_match("me$ow", R"(\(me$\)o[wW])", basic_or_grep);
    g_regexTester.should_not_match("meow", R"(\(me$\)o[wW])", basic_or_grep);

    {
        const test_regex singlegroup_anchor(&g_regexTester, R"(\(meo[wW]$\))", basic_or_grep);
        singlegroup_anchor.should_search_match("kitten_meow", "meow");
        singlegroup_anchor.should_search_fail("kitten_meow$");
        singlegroup_anchor.should_search_fail("homeowner");
        singlegroup_anchor.should_search_fail("homeow$ner");
    }
    {
        const test_regex suffixedgroup_anchor(&g_regexTester, R"(\(meo[wW]$\).*)", basic_or_grep);
        suffixedgroup_anchor.should_search_match("kitten_meow", "meow");
        suffixedgroup_anchor.should_search_fail("kitten_meow$");
        suffixedgroup_anchor.should_search_fail("homeowner");
        suffixedgroup_anchor.should_search_fail("homeow$ner");
    }
    {
        const test_regex firstgroup_anchor(&g_regexTester, R"(\(meo[wW]$\)\(.*\))", basic_or_grep);
        firstgroup_anchor.should_search_match("kitten_meow", "meow");
        firstgroup_anchor.should_search_fail("kitten_meow$");
        firstgroup_anchor.should_search_fail("homeowner");
        firstgroup_anchor.should_search_fail("homeow$ner");
    }
    {
        const test_regex nested_anchor(&g_regexTester, R"(\(\(meo[wW]$\)$\).*)", basic_or_grep);
        nested_anchor.should_search_match("kitten_meow", "meow");
        nested_anchor.should_search_fail("kitten_meow$");
        nested_anchor.should_search_fail("kitten_meow$$");
        nested_anchor.should_search_fail("homeowner");
        nested_anchor.should_search_fail("homeow$ner");
        nested_anchor.should_search_fail("homeow$$ner");
    }
    {
        const test_regex double_dollars(&g_regexTester, R"(\(meo[wW]$$\).*)", basic_or_grep);
        double_dollars.should_search_fail("kitten_meow");
        double_dollars.should_search_match("kitten_meow$", "meow$");
        double_dollars.should_search_fail("kitten_meow$$");
        double_dollars.should_search_fail("homeowner");
        double_dollars.should_search_fail("homeow$ner");
        double_dollars.should_search_fail("homeow$$ner");
    }

    // Validate that there is no special behavior near bars,
    // as they are alternation operators in regex modes other than basic or grep.
    {
        const test_regex middle_bar(&g_regexTester, "a|a$", basic_or_grep);
        middle_bar.should_search_match("a|a", "a|a");
        middle_bar.should_search_fail("a|a$");
        middle_bar.should_search_fail("a|ab");
        middle_bar.should_search_fail("a");
    }
    {
        const test_regex group_middle_bar(&g_regexTester, R"(\(a|a\)$)", basic_or_grep);
        group_middle_bar.should_search_match("a|a", "a|a");
        group_middle_bar.should_search_fail("a|a$");
        group_middle_bar.should_search_fail("a|ab");
        group_middle_bar.should_search_fail("a");
    }
    {
        const test_regex middle_bar_with_dollar(&g_regexTester, "a$|b$", basic_or_grep);
        middle_bar_with_dollar.should_search_match("a$|b", "a$|b");
        middle_bar_with_dollar.should_search_fail("a|b");
        middle_bar_with_dollar.should_search_fail("a$|b$");
        middle_bar_with_dollar.should_search_fail("a$|bc");
        middle_bar_with_dollar.should_search_fail("a");
        middle_bar_with_dollar.should_search_fail("b");
    }
    {
        const test_regex group_middle_bar_with_dollar(&g_regexTester, R"(\(a$|b\)$)", basic_or_grep);
        group_middle_bar_with_dollar.should_search_match("a$|b", "a$|b");
        group_middle_bar_with_dollar.should_search_fail("a|b");
        group_middle_bar_with_dollar.should_search_fail("a$|b$");
        group_middle_bar_with_dollar.should_search_fail("a$|bc");
        group_middle_bar_with_dollar.should_search_fail("a");
        group_middle_bar_with_dollar.should_search_fail("b");
    }
}

void test_gh_5362_basic() {
    // test cases specific for basic regular expressions
    {
        const test_regex middle_nl(&g_regexTester, "a\na$", basic);
        middle_nl.should_search_match("a\na", "a\na");
        middle_nl.should_search_fail("a\na$");
        middle_nl.should_search_fail("a\nab");
        middle_nl.should_search_fail("a");
    }
    {
        const test_regex group_middle_nl(&g_regexTester, "\\(a\na\\)$", basic);
        group_middle_nl.should_search_match("a\na", "a\na");
        group_middle_nl.should_search_fail("a\na$");
        group_middle_nl.should_search_fail("a\nab");
        group_middle_nl.should_search_fail("a");
    }
    {
        const test_regex middle_nl_with_dollar(&g_regexTester, "a$\nb$", basic);
        middle_nl_with_dollar.should_search_match("a$\nb", "a$\nb");
        middle_nl_with_dollar.should_search_fail("a\nb");
        middle_nl_with_dollar.should_search_fail("a$\nb$");
        middle_nl_with_dollar.should_search_fail("a$\nbc");
        middle_nl_with_dollar.should_search_fail("a");
        middle_nl_with_dollar.should_search_fail("b");
    }
    {
        const test_regex group_middle_nl_with_dollar(&g_regexTester, "\\(a$\nb\\)$", basic);
        group_middle_nl_with_dollar.should_search_match("a$\nb", "a$\nb");
        group_middle_nl_with_dollar.should_search_fail("a\nb");
        group_middle_nl_with_dollar.should_search_fail("a$\nb$");
        group_middle_nl_with_dollar.should_search_fail("a$\nbc");
        group_middle_nl_with_dollar.should_search_fail("a");
        group_middle_nl_with_dollar.should_search_fail("b");
    }
}

void test_gh_5362_grep() {
    // test cases specific for grep mode
    {
        const test_regex middle_nl(&g_regexTester, "a\na$", grep);
        middle_nl.should_search_match("a\na$", "a");
        middle_nl.should_search_match("a\nab", "a");
        middle_nl.should_search_match("a", "a");
        middle_nl.should_search_fail("b");
    }
    {
        // This regular expression is not accepted by POSIX grep, but currently the regex parser does not reject it.
        // If the parser is changed to reject it, adjust this test case.
        const test_regex group_middle_nl(&g_regexTester, "\\(a\na\\)$", grep);
        group_middle_nl.should_search_match("a\na", "a\na");
        group_middle_nl.should_search_fail("a\na$");
        group_middle_nl.should_search_fail("a\nac");
        group_middle_nl.should_search_fail("a");
    }
    {
        const test_regex middle_nl_with_dollar(&g_regexTester, "a$\nb$", grep);
        middle_nl_with_dollar.should_search_match("a$\nb", "b");
        middle_nl_with_dollar.should_search_match("a\nb", "b");
        middle_nl_with_dollar.should_search_match("ba", "a");
        middle_nl_with_dollar.should_search_match("a", "a");
        middle_nl_with_dollar.should_search_match("b", "b");
        middle_nl_with_dollar.should_search_match("ab", "b");
        middle_nl_with_dollar.should_search_fail("a$");
        middle_nl_with_dollar.should_search_fail("ac");
        middle_nl_with_dollar.should_search_fail("b$");
        middle_nl_with_dollar.should_search_fail("bc");
    }
    {
        // This regular expression is not accepted by POSIX grep, but currently the regex parser does not reject it.
        // If the parser is changed to reject it, adjust this test case.
        const test_regex group_middle_nl_with_dollar(&g_regexTester, "\\(a$\nb\\)$", grep);
        group_middle_nl_with_dollar.should_search_match("a$\nb", "a$\nb");
        group_middle_nl_with_dollar.should_search_fail("a\nb");
        group_middle_nl_with_dollar.should_search_fail("a$\nb$");
        group_middle_nl_with_dollar.should_search_fail("a$\nbc");
        group_middle_nl_with_dollar.should_search_fail("a");
        group_middle_nl_with_dollar.should_search_fail("b");
    }
}

void test_gh_5362() {
    // GH-5362: `<regex>`: Properly parse dollar anchors in basic and grep mode
    test_gh_5362_syntax_option(basic);
    test_gh_5362_syntax_option(grep);

    test_gh_5362_basic();
    test_gh_5362_grep();
}

void test_gh_5364() {
    // GH-5364 <regex>: Allow initial ] to start character ranges in POSIX regular expressions
    for (syntax_option_type option : {basic, extended, awk, grep, egrep}) {
        g_regexTester.should_match("]", "[]-_]", option);
        g_regexTester.should_match("^", "[]-_]", option);
        g_regexTester.should_match("_", "[]-_]", option);
        g_regexTester.should_not_match("-", "[]-_]", option);

        g_regexTester.should_not_match("]", "[^]-_]", option);
        g_regexTester.should_not_match("^", "[^]-_]", option);
        g_regexTester.should_not_match("_", "[^]-_]", option);
        g_regexTester.should_match("-", "[^]-_]", option);

        g_regexTester.should_match("]", "[]a]", option);
        g_regexTester.should_match("a", "[]a]", option);
        g_regexTester.should_not_match("_", "[]a]", option);
        g_regexTester.should_not_match("a]", "[]a]", option);
        g_regexTester.should_not_match("]a", "[]a]", option);
        g_regexTester.should_not_match("__", "[]a]", option);

        g_regexTester.should_not_match("]", "[^]a]", option);
        g_regexTester.should_not_match("a", "[^]a]", option);
        g_regexTester.should_match("_", "[^]a]", option);
        g_regexTester.should_not_match("a]", "[^]a]", option);
        g_regexTester.should_not_match("]a", "[^]a]", option);
        g_regexTester.should_not_match("__", "[^]a]", option);

        g_regexTester.should_throw("[]", error_brack, option);
        g_regexTester.should_throw("[^]", error_brack, option);
    }

    g_regexTester.should_throw("[]-_]", error_brack, ECMAScript);
    g_regexTester.should_throw("[^]-_]", error_brack, ECMAScript);
    g_regexTester.should_throw("[]a]", error_brack, ECMAScript);
    g_regexTester.should_throw("[^]a]", error_brack, ECMAScript);

    g_regexTester.should_not_match("c", "[]", ECMAScript);
    g_regexTester.should_match("c", "[^]", ECMAScript);
}

void test_gh_5365() {
    // GH-5365: <regex>: Implementation divergence for capture group behavior:
    // Capture groups were not correctly cleared at the beginning of repetitions in ECMAScript mode.
    for (string pattern : {"^(?:(a)|(b)|(c)|(d))+$", "^(?:(a)|(b)|(c)|(d))+?$", "^(?:(a)|(b)|(c)|(d)){4,}$"}) {
        test_regex captures_in_repeated_noncapturing_group(&g_regexTester, pattern);
        captures_in_repeated_noncapturing_group.should_search_match_capture_groups(
            "acbd", "acbd", match_default, {{-1, -1}, {-1, -1}, {-1, -1}, {3, 4}});
        captures_in_repeated_noncapturing_group.should_search_match_capture_groups(
            "adcba", "adcba", match_default, {{4, 5}, {-1, -1}, {-1, -1}, {-1, -1}});
    }

    {
        test_regex captures_in_repeated_noncapturing_group(&g_regexTester, "^(?:(a)|(b)|(c)|(d)){5}$");
        captures_in_repeated_noncapturing_group.should_search_fail("acbd");
        captures_in_repeated_noncapturing_group.should_search_match_capture_groups(
            "adcba", "adcba", match_default, {{4, 5}, {-1, -1}, {-1, -1}, {-1, -1}});
    }

    {
        test_regex captures_in_questionmark_quantifiers(&g_regexTester, "(z)((a+)?(b+)?(c))*");
        captures_in_questionmark_quantifiers.should_search_match_capture_groups(
            "zaacbbbcac", "zaacbbbcac", match_default, {{0, 1}, {8, 10}, {8, 9}, {-1, -1}, {9, 10}});
        captures_in_questionmark_quantifiers.should_search_match_capture_groups(
            "zaacbbbcbbc", "zaacbbbcbbc", match_default, {{0, 1}, {8, 11}, {-1, -1}, {8, 10}, {10, 11}});
        captures_in_questionmark_quantifiers.should_search_match_capture_groups(
            "zaacbbbcabbc", "zaacbbbcabbc", match_default, {{0, 1}, {8, 12}, {8, 9}, {9, 11}, {11, 12}});
    }
}

void test_gh_5371() {
    // GH-5371 <regex>: \b and \B are backwards on empty strings
    g_regexTester.should_not_match("", R"(\b)");
    g_regexTester.should_match("", R"(\B)");
}

void test_gh_5374() {
    // GH-5374: <regex>: Back-references to unmatched capture groups
    // should not match in POSIX basic regular expressions
    for (syntax_option_type option : {basic, grep}) {
        g_regexTester.should_not_match("", R"(\(.\)*\1)", option);
        g_regexTester.should_match("", R"(\(.*\)\1)", option);
        g_regexTester.should_not_match("bc", R"(\(a\)*b\1c)", option);
        g_regexTester.should_match("bc", R"(\(a*\)b\1c)", option);
    }

    // ECMAScript's behavior is different:
    g_regexTester.should_match("", R"((.)*\1)", ECMAScript);
    g_regexTester.should_match("", R"((.*)\1)", ECMAScript);
    g_regexTester.should_match("bc", R"((a)*b\1c)", ECMAScript);
    g_regexTester.should_match("bc", R"((a*)b\1c)", ECMAScript);
}

void test_gh_5377() {
    // GH-5377 <regex>: Do not reset matched capture groups in POSIX regexes
    for (syntax_option_type option : {extended, awk, egrep}) {
        test_regex abcd_regex(&g_regexTester, R"(^((a)|(b)|(c)|(d))+$)", option);
        abcd_regex.should_search_match_capture_groups(
            "abcd", "abcd", match_default, {{3, 4}, {0, 1}, {1, 2}, {2, 3}, {3, 4}});
        abcd_regex.should_search_match_capture_groups(
            "acbd", "acbd", match_default, {{3, 4}, {0, 1}, {2, 3}, {1, 2}, {3, 4}});
        abcd_regex.should_search_match_capture_groups(
            "dcba", "dcba", match_default, {{3, 4}, {3, 4}, {2, 3}, {1, 2}, {0, 1}});
    }

    for (syntax_option_type option : {basic, grep}) {
        test_regex abcd_regex(&g_regexTester, R"(^\(\(a\)*\(b\)*\(c\)*\(d\)*\)*$)", option);
        abcd_regex.should_search_match_capture_groups(
            "abcd", "abcd", match_default, {{0, 4}, {0, 1}, {1, 2}, {2, 3}, {3, 4}});
        abcd_regex.should_search_match_capture_groups(
            "acbd", "acbd", match_default, {{2, 4}, {0, 1}, {2, 3}, {1, 2}, {3, 4}});
        abcd_regex.should_search_match_capture_groups(
            "dcba", "dcba", match_default, {{3, 4}, {3, 4}, {2, 3}, {1, 2}, {0, 1}});

        test_regex backref_regex(&g_regexTester, R"(^\(\(a\)\{0,1\}\(\2b\)\{0,1\}\)*)", option);
        backref_regex.should_search_match_capture_groups("aaababb", "aaabab", match_default, {{4, 6}, {1, 2}, {4, 6}});
    }

    {
        // ECMAScript's behavior is different:
        test_regex abcd_regex(&g_regexTester, R"(^((a)|(b)|(c)|(d))+$)", ECMAScript);
        abcd_regex.should_search_match_capture_groups(
            "abcd", "abcd", match_default, {{3, 4}, {-1, -1}, {-1, -1}, {-1, -1}, {3, 4}});
        abcd_regex.should_search_match_capture_groups(
            "acbd", "acbd", match_default, {{3, 4}, {-1, -1}, {-1, -1}, {-1, -1}, {3, 4}});
        abcd_regex.should_search_match_capture_groups(
            "dcba", "dcba", match_default, {{3, 4}, {3, 4}, {-1, -1}, {-1, -1}, {-1, -1}});

        test_regex backref_regex(&g_regexTester, R"(^((a){0,1}(\2b){0,1})*)", ECMAScript);
        backref_regex.should_search_match_capture_groups(
            "aaababb", "aaababb", match_default, {{6, 7}, {-1, -1}, {6, 7}});
    }
}

void test_gh_5490() {
    // GH-5490: Optional empty repetitions are illegal

    // ECMA-262 15.10.2.5 "Term":
    // "If min is zero and y's endIndex is equal to x's endIndex, then return failure."
    // So if no additional repetition is required due to minimum requirements, the match should be rejected.

    // Similarly, POSIX 9.3.6 and 9.4.6 state that a null expression can only be matched if this is the only match or it
    // is necessary to satisfy the minimum number of repetitions.
    // Note the subtle difference that the empty match is allowed if it is the only match.
    for (string pattern : {"()*", "()?", "()*?", "()??", "(){0,}", "(){0,}?", "(){0,1}", "(){0,1}?"}) {
        test_regex quantified_empty_regex_ecma(&g_regexTester, pattern, ECMAScript);
        quantified_empty_regex_ecma.should_search_match_capture_groups("", "", match_default, {{-1, -1}});
        quantified_empty_regex_ecma.should_search_match_capture_groups("b", "", match_default, {{-1, -1}});

        // empty groups are not allowed in EREs
    }

    for (string pattern : {"()+", "()+?", "(){2,}?", "(){1}"}) {
        test_regex quantified_empty_regex_ecma(&g_regexTester, pattern, ECMAScript);
        quantified_empty_regex_ecma.should_search_match_capture_groups("", "", match_default, {{0, 0}});
        quantified_empty_regex_ecma.should_search_match_capture_groups("b", "", match_default, {{0, 0}});

        // empty groups are not allowed in EREs
    }

    for (auto option : {basic, grep}) {
        test_regex quantified_empty_regex_bre(&g_regexTester, R"(\(\)*)", option);
        quantified_empty_regex_bre.should_search_match_capture_groups("", "", match_default, {{0, 0}});
        quantified_empty_regex_bre.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
    }

    for (auto option : {ECMAScript, extended, egrep, awk}) {
        test_regex simple_sequence_regex_ecma_or_ere(&g_regexTester, "(ab)*", option);
        simple_sequence_regex_ecma_or_ere.should_search_match_capture_groups("", "", match_default, {{-1, -1}});
        simple_sequence_regex_ecma_or_ere.should_search_match_capture_groups("b", "", match_default, {{-1, -1}});
        simple_sequence_regex_ecma_or_ere.should_search_match_capture_groups("ababcc", "abab", match_default, {{2, 4}});
    }

    for (auto option : {basic, grep}) {
        test_regex simple_sequence_regex_bre(&g_regexTester, R"(\(ab\)*)", option);
        simple_sequence_regex_bre.should_search_match_capture_groups("", "", match_default, {{-1, -1}});
        simple_sequence_regex_bre.should_search_match_capture_groups("b", "", match_default, {{-1, -1}});
        simple_sequence_regex_bre.should_search_match_capture_groups("ababcc", "abab", match_default, {{2, 4}});
    }

    for (string pattern : {"(ab(?=ab))*", "(ab(?!cc))*"}) {
        test_regex nested_assertion_regex_ecma(&g_regexTester, pattern, ECMAScript);
        nested_assertion_regex_ecma.should_search_match_capture_groups("", "", match_default, {{-1, -1}});
        nested_assertion_regex_ecma.should_search_match_capture_groups("b", "", match_default, {{-1, -1}});
        nested_assertion_regex_ecma.should_search_match_capture_groups("ababcc", "ab", match_default, {{0, 2}});
        nested_assertion_regex_ecma.should_search_match_capture_groups("abababcc", "abab", match_default, {{2, 4}});
    }

    for (string pattern : {"(a*)*", "(a?)*", "(a?)?"}) {
        test_regex nested_quantifier_regex_ecma(&g_regexTester, pattern, ECMAScript);
        nested_quantifier_regex_ecma.should_search_match_capture_groups("", "", match_default, {{-1, -1}});
        nested_quantifier_regex_ecma.should_search_match_capture_groups("b", "", match_default, {{-1, -1}});
        nested_quantifier_regex_ecma.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});

        for (auto option : {extended, egrep, awk}) {
            test_regex nested_quantifier_regex_ere(&g_regexTester, pattern, option);
            nested_quantifier_regex_ere.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            nested_quantifier_regex_ere.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
            nested_quantifier_regex_ere.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});
        }
    }

    for (string pattern : {R"(\(a*\)*)", R"(\(a\{0,1\}\)*)", R"(\(a\{0,1\}\)\{0,1\})"}) {
        for (auto option : {basic, grep}) {
            test_regex nested_quantifier_regex_bre(&g_regexTester, pattern, option);
            nested_quantifier_regex_bre.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            nested_quantifier_regex_bre.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
            nested_quantifier_regex_bre.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});
        }
    }

    for (string pattern : {"(a*)+", "(a?)+"}) {
        for (auto option : {ECMAScript, extended, egrep, awk}) {
            test_regex plus_quantifier_regex_ecma_or_ere(&g_regexTester, pattern, option);
            plus_quantifier_regex_ecma_or_ere.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            plus_quantifier_regex_ecma_or_ere.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
            plus_quantifier_regex_ecma_or_ere.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});
        }
    }

    for (string pattern : {R"(\(a*\)\{1,\})", R"(\(a\{0,1\}\)\{1,\})"}) {
        for (auto option : {basic, grep}) {
            test_regex plus_quantifier_regex_bre(&g_regexTester, pattern, option);
            plus_quantifier_regex_bre.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            plus_quantifier_regex_bre.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
            plus_quantifier_regex_bre.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});
        }
    }

    for (string pattern : {"(a*){1}", "(a?){1}"}) {
        for (auto option : {ECMAScript, extended, egrep, awk}) {
            test_regex repeat_once_regex_ecma_or_ere(&g_regexTester, pattern, option);
            repeat_once_regex_ecma_or_ere.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            repeat_once_regex_ecma_or_ere.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
            repeat_once_regex_ecma_or_ere.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});
        }
    }

    for (string pattern : {R"(\(a*\)\{1\})", R"(\(a\{0,1\}\)\{1\})"}) {
        for (auto option : {basic, grep}) {
            test_regex repeat_once_regex_bre(&g_regexTester, pattern, option);
            repeat_once_regex_bre.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            repeat_once_regex_bre.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
            // leftmost-longest rule according to Boost semantics
            repeat_once_regex_bre.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});
        }
    }

    for (string pattern : {"(a*){2}", "(a?){2}"}) {
        test_regex repeat_twice_regex_ecma(&g_regexTester, pattern, ECMAScript);
        repeat_twice_regex_ecma.should_search_match_capture_groups("", "", match_default, {{0, 0}});
        repeat_twice_regex_ecma.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
        repeat_twice_regex_ecma.should_search_match_capture_groups("a", "a", match_default, {{1, 1}});

        for (auto option : {extended, egrep, awk}) {
            test_regex repeat_twice_regex_ere(&g_regexTester, pattern, option);
            repeat_twice_regex_ere.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            repeat_twice_regex_ere.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
            // leftmost-longest rule according to Boost semantics
            repeat_twice_regex_ere.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});
        }
    }

    for (string pattern : {R"(\(a*\)\{2\})", R"(\(a\{0,1\}\)\{2\})"}) {
        for (auto option : {basic, grep}) {
            test_regex repeat_twice_regex_bre(&g_regexTester, pattern, option);
            repeat_twice_regex_bre.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            repeat_twice_regex_bre.should_search_match_capture_groups("b", "", match_default, {{0, 0}});
            // leftmost-longest rule according to Boost semantics
            repeat_twice_regex_bre.should_search_match_capture_groups("a", "a", match_default, {{0, 1}});
        }
    }

    for (string pattern : {"(a?a?){2}", "(a?a?)+"}) {
        test_regex repeated_double_question_regex_ecma(&g_regexTester, pattern, ECMAScript);
        repeated_double_question_regex_ecma.should_search_match_capture_groups("", "", match_default, {{0, 0}});
        repeated_double_question_regex_ecma.should_search_match_capture_groups("bbb", "", match_default, {{0, 0}});
        repeated_double_question_regex_ecma.should_search_match_capture_groups("aaa", "aaa", match_default, {{2, 3}});

        for (auto option : {extended, egrep, awk}) {
            test_regex repeated_double_question_regex_ere(&g_regexTester, pattern, option);
            repeated_double_question_regex_ere.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            repeated_double_question_regex_ere.should_search_match_capture_groups("bbb", "", match_default, {{0, 0}});
            // leftmost-longest rule according to Boost semantics
            repeated_double_question_regex_ere.should_search_match_capture_groups(
                "aaa", "aaa", match_default, {{1, 3}});
        }
    }

    for (string pattern : {R"(\(a\{0,1\}a\{0,1\}\)\{2\})", R"(\(a\{0,1\}a\{0,1\}\)\{1,\})"}) {
        for (auto option : {basic, grep}) {
            test_regex repeated_double_question_regex_bre(&g_regexTester, pattern, option);
            repeated_double_question_regex_bre.should_search_match_capture_groups("", "", match_default, {{0, 0}});
            repeated_double_question_regex_bre.should_search_match_capture_groups("bbb", "", match_default, {{0, 0}});
            // leftmost-longest rule according to Boost semantics
            repeated_double_question_regex_bre.should_search_match_capture_groups(
                "aaa", "aaa", match_default, {{1, 3}});
        }
    }

    {
        test_regex backref_ecma(&g_regexTester, R"(a(b?)+c\1d)", ECMAScript);
        backref_ecma.should_search_fail("abcd");
        backref_ecma.should_search_match_capture_groups("acd", "acd", match_default, {{1, 1}});
        backref_ecma.should_search_match_capture_groups("abcbd", "abcbd", match_default, {{1, 2}});
    }

    for (auto option : {basic, grep}) {
        test_regex backref_bre(&g_regexTester, R"(a\(b\{0,1\}\)\{1,\}c\1d)", option);
        backref_bre.should_search_fail("abcd");
        backref_bre.should_search_match_capture_groups("acd", "acd", match_default, {{1, 1}});
        backref_bre.should_search_match_capture_groups("abcbd", "abcbd", match_default, {{1, 2}});
    }

    {
        test_regex backref_min_repeat_ecma(&g_regexTester, R"((a?){3,4}b\1c)", ECMAScript);
        backref_min_repeat_ecma.should_search_match_capture_groups("aabc", "aabc", match_default, {{2, 2}});
    }

    for (auto option : {basic, grep}) {
        test_regex backref_min_repeat_bre(&g_regexTester, R"(\(a\{0,1\}\)\{3,4\}b\1c)", option);
        backref_min_repeat_bre.should_search_match_capture_groups("aabc", "aabc", match_default, {{2, 2}});
    }
}

void test_gh_5509() {
    // GH-5509 extended the matcher's skip optimization
    // to regexes starting with a loop with at least one repetition,
    // speeding up searches for such regexes

    {
        test_regex char_plus_regex(&g_regexTester, "(a+)");
        char_plus_regex.should_search_match_capture_groups("blwerofaaweraf", "aa", match_default, {{7, 9}});
        char_plus_regex.should_search_fail("blwerofwerf");
    }

    {
        test_regex charclass_plus_regex(&g_regexTester, "([fa]+)");
        charclass_plus_regex.should_search_match_capture_groups("blwerofaaweraf", "faa", match_default, {{6, 9}});
        charclass_plus_regex.should_search_fail("blwerower");
    }

    {
        test_regex string_plus_regex(&g_regexTester, "((?:aw)+)");
        string_plus_regex.should_search_match_capture_groups("blwerofaawaweraf", "awaw", match_default, {{8, 12}});
        string_plus_regex.should_search_fail("blwerofaerwaf");
    }

    {
        test_regex anchored_string_plus_regex_multi(&g_regexTester, "((?:^aw)+)", multiline);
        anchored_string_plus_regex_multi.should_search_match_capture_groups(
            "blwerofa\nawaweraf", "aw", match_default, {{9, 11}});
        anchored_string_plus_regex_multi.should_search_fail("blwerof\naerwaf");
    }

    {
        test_regex anchored_string_plus_regex(&g_regexTester, "((?:^aw)+)");
        anchored_string_plus_regex.should_search_fail("blwerofa\nawaweraf");
        anchored_string_plus_regex.should_search_fail("blwerof\naerwaf");
    }

    {
        test_regex anchored_string_plus_regex_multi(&g_regexTester, "((?:$\naw)+)", multiline);
        anchored_string_plus_regex_multi.should_search_match_capture_groups(
            "blwerofa\nawaweraf", "\naw", match_default, {{8, 11}});
        anchored_string_plus_regex_multi.should_search_fail("blwerof\naerwaf");
    }

    {
        test_regex anchored_string_plus_regex(&g_regexTester, "((?:$\naw)+)");
        anchored_string_plus_regex.should_search_fail("blwerofa\nawaweraf");
        anchored_string_plus_regex.should_search_fail("blwerof\naerwaf");
    }

    {
        test_regex string_star_string_regex(&g_regexTester, "((?:aw)*fa)");
        string_star_string_regex.should_search_match_capture_groups(
            "blwerofaawawfaeraf", "fa", match_default, {{6, 8}});
        string_star_string_regex.should_search_match_capture_groups(
            "blweroawawfaeraf", "awawfa", match_default, {{6, 12}});
        string_star_string_regex.should_search_match("blwerofaerwaf", "fa");
        string_star_string_regex.should_search_fail("blweroerwaf");
    }
}

void test_gh_5576() {
    // GH-5576 sped up searches for regexes that start with assertions
    // by extending the skip heuristic in the matcher.
    // We test here that the skip heuristic is correct
    // for positive and negative lookahead assertions.
    g_regexTester.should_replace_to("AbGweEfFllLLlffflElF", "(?=[[:lower:]][[:upper:]])[fFlL]{2}", R"(X$&)",
        match_default, "AbGweEXfFlXlLLlffflEXlF");
    g_regexTester.should_replace_to("AbGweEfFllLLlffflElF", "(?![[:upper:]]|[[:lower:]]{2})[fFlL]{2}", R"(X$&)",
        match_default, "AbGweEXfFlXlLLlffflEXlF");
}

void test_gh_5672() {
    // GH-5672: Speed up skip optimization for default `regex_traits` in `collate` mode
    // The PR added a faster branch in the skip optimization when matching in collate mode
    // for default `regex_traits<char>` and `regex_traits<wchar_t>`.
    // The following tests check that searching still works correctly when the faster branch is engaged.
    {
        test_regex collating_re(&g_regexTester, "g", regex_constants::collate);

        collating_re.should_search_match("abcdefghijklmnopqrstuvwxyz", "g");
        collating_re.should_search_fail("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
        collating_re.should_search_match("zyxwvutsrqponmlkjihgfedcba", "g");
        collating_re.should_search_fail("ZYXWVUTSRQPONMLKJIHGFEDCBA");
        collating_re.should_search_fail("zyxwvutsrqponmlkjihedcba");
    }

    {
        test_wregex collating_re(&g_regexTester, L"g", regex_constants::collate);

        collating_re.should_search_match(L"abcdefghijklmnopqrstuvwxyz", L"g");
        collating_re.should_search_fail(L"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
        collating_re.should_search_match(L"zyxwvutsrqponmlkjihgfedcba", L"g");
        collating_re.should_search_fail(L"ZYXWVUTSRQPONMLKJIHGFEDCBA");
        collating_re.should_search_fail(L"zyxwvutsrqponmlkjihedcba");
    }
}

void test_gh_5774() {
    // GH-5774: Process non-greedy and longest-mode simple loops non-recursively.
    // This extends our test coverage on non-greedy simple loops with bounded number of repetitions.
    g_regexTester.should_not_match("", "a+?");
    g_regexTester.should_match("b", "a{0}?b");
    g_regexTester.should_not_match("ab", "a{0}?b");
    g_regexTester.should_match("ab", "a{0,1}?b");
    g_regexTester.should_not_match("aab", "a{0,1}?b");
    g_regexTester.should_match("aab", "a{0,2}?b");
    g_regexTester.should_match("aab", "a{1,2}?b");
    g_regexTester.should_not_match("aab", "a{1}?b");
    g_regexTester.should_not_match("aaab", "a{1,2}?b");
    g_regexTester.should_match("aaab", "a{1,3}?b");
}

void test_gh_5790() {
    // GH-5790: Process greedy simple loops non-recursively.
    // This extends our test coverage on (mainly greedy) simple loops.

    // GH-6499: Accelerate greedy single-character loops
    // Also test correct handling of `collate` mode
    // for implementation-defined regex traits.
    for (syntax_option_type options : {ECMAScript, regex_constants::collate}) {
        g_regexTester.should_not_match("", "a+", options);
        g_regexTester.should_match("b", "a{0}b", options);
        g_regexTester.should_not_match("ab", "a{0}b", options);
        g_regexTester.should_match("ab", "a{0,1}b", options);
        g_regexTester.should_not_match("aab", "a{0,1}b", options);
        g_regexTester.should_match("aab", "a{0,2}b", options);
        g_regexTester.should_match("aab", "a{1,2}b", options);
        g_regexTester.should_not_match("aab", "a{1}b", options);
        g_regexTester.should_not_match("aaab", "a{1,2}b", options);
        g_regexTester.should_match("aaab", "a{1,3}b", options);
    }

    // Check that greedy and non-greedy search find the appropriate match.
    // For the following regexes, greedy and leftmost-longest search yield the same matches.
    for (syntax_option_type options : {ECMAScript, extended, regex_constants::collate}) {
        {
            test_regex greedy_a_star(&g_regexTester, "a*", options);
            greedy_a_star.should_search_match("aaaaaaaaaa", "aaaaaaaaaa");
        }

        {
            test_regex bounded_greedy_a_rep(&g_regexTester, "a{5}", options);
            bounded_greedy_a_rep.should_search_match("aaaaaaaaaa", "aaaaa");
        }

        {
            test_regex upper_bounded_greedy_a_rep(&g_regexTester, "a{0,5}", options);
            upper_bounded_greedy_a_rep.should_search_match("aaaaaaaaaa", "aaaaa");
        }

        {
            test_regex lower_bounded_greedy_a_rep(&g_regexTester, "a{4,1000}", options);
            lower_bounded_greedy_a_rep.should_search_match("aaaaaaaaaa", "aaaaaaaaaa");
        }

        {
            test_regex lower_and_upper_bounded_greedy_a_rep(&g_regexTester, "a{2,5}", options);
            lower_and_upper_bounded_greedy_a_rep.should_search_match("aaaaaaaaaa", "aaaaa");
        }

        {
            test_regex too_large_min_greedy_a_rep(&g_regexTester, "a{11,1000}", options);
            too_large_min_greedy_a_rep.should_search_fail("aaaaaaaaaa");
        }
    }

    {
        test_regex nongreedy_a_star(&g_regexTester, "a*?");
        nongreedy_a_star.should_search_match("aaaaaaaaaa", "");
    }

    {
        test_regex bounded_nongreedy_a_rep(&g_regexTester, "a{5}?");
        bounded_nongreedy_a_rep.should_search_match("aaaaaaaaaa", "aaaaa");
    }

    {
        test_regex upper_bounded_nongreedy_a_rep(&g_regexTester, "a{0,5}?");
        upper_bounded_nongreedy_a_rep.should_search_match("aaaaaaaaaa", "");
    }

    {
        test_regex lower_bounded_nongreedy_a_rep(&g_regexTester, "a{4,1000}?");
        lower_bounded_nongreedy_a_rep.should_search_match("aaaaaaaaaa", "aaaa");
    }

    {
        test_regex lower_and_upper_bounded_nongreedy_a_rep(&g_regexTester, "a{2,5}?");
        lower_and_upper_bounded_nongreedy_a_rep.should_search_match("aaaaaaaaaa", "aa");
    }

    {
        test_regex too_large_min_nongreedy_a_rep(&g_regexTester, "a{11,1000}?");
        too_large_min_nongreedy_a_rep.should_search_fail("aaaaaaaaaa");
    }
}

void test_gh_5792() {
    // GH-5792: <regex>: regex_match() throws regex_error(error_stack)
    // when a repeated pattern contains a lookahead assertion
    g_regexTester.should_match("", "(?:(?=ab))*");
    g_regexTester.should_match("", "(?:(?!ab))*");
    g_regexTester.should_not_match("bc", "(?:(?=ab))+bc");
    g_regexTester.should_match("bc", "(?:(?!ab))+bc");
}

void test_gh_5797() {
    // GH-5797: <regex>: Loops with bounded number of repetitions and context-dependent empty alternative are mishandled
    g_regexTester.should_match("bc", "(?:b|c|(?=bc)){3}");
    g_regexTester.should_match("bc", "(^|b|c){3}");
    g_regexTester.should_match("bc", "(^|b|c){3}", regex_constants::extended);
}

void test_gh_5798() {
    // GH-5798: <regex>: Process generic loops non-recursively.
    // This extends our test coverage on non-simple loops,
    // especially on bounds on the number of repetitions.
    for (string quantifier_suffix : {"", "?"}) {
        g_regexTester.should_not_match("", "(a|bc)+" + quantifier_suffix);
        g_regexTester.should_match("b", "(a|cd){0}?b" + quantifier_suffix);
        g_regexTester.should_not_match("ab", "(a|cd){0}?b" + quantifier_suffix);
        g_regexTester.should_match("ab", "(a|cd){0,1}?b" + quantifier_suffix);
        g_regexTester.should_not_match("aab", "(a|cd){0,1}?b" + quantifier_suffix);
        g_regexTester.should_match("acdb", "(a|cd){0,2}?b" + quantifier_suffix);
        g_regexTester.should_match("cdab", "(a|cd){1,2}?b" + quantifier_suffix);
        g_regexTester.should_not_match("acdb", "(a|cd){1}?b" + quantifier_suffix);
        g_regexTester.should_not_match("cdacdb", "(a|cd){1,2}?b" + quantifier_suffix);
        g_regexTester.should_match("cdacdb", "(a|cd){1,3}?b" + quantifier_suffix);
        g_regexTester.should_match("a", "(a|(?=^)){2}" + quantifier_suffix);
    }

    // Check that greedy and non-greedy search find the appropriate match.
    // For the following regexes, greedy and leftmost-longest search yield the same matches.
    for (syntax_option_type options : {ECMAScript, extended}) {
        {
            test_regex greedy_a_or_bc_star(&g_regexTester, "(a|bc)*", options);
            greedy_a_or_bc_star.should_search_match("aabcabcabcbcaa", "aabcabcabcbcaa");
        }

        {
            test_regex bounded_greedy_a_or_bc_rep(&g_regexTester, "(a|bc){5}", options);
            bounded_greedy_a_or_bc_rep.should_search_match("aabcabcabcbcaa", "aabcabc");
        }

        {
            test_regex upper_bounded_greedy_a_or_bc_rep(&g_regexTester, "(a|bc){0,5}", options);
            upper_bounded_greedy_a_or_bc_rep.should_search_match("aabcabcabcbcaa", "aabcabc");
        }

        {
            test_regex lower_bounded_greedy_a_or_bc_rep(&g_regexTester, "(a|bc){4,1000}", options);
            lower_bounded_greedy_a_or_bc_rep.should_search_match("aabcabcabcbcaa", "aabcabcabcbcaa");
        }

        {
            test_regex lower_and_upper_bounded_greedy_a_or_bc_rep(&g_regexTester, "(a|bc){2,5}", options);
            lower_and_upper_bounded_greedy_a_or_bc_rep.should_search_match("aabcabcabcbcaa", "aabcabc");
        }

        {
            test_regex too_large_min_greedy_a_or_bc_rep(&g_regexTester, "(a|bc){11,1000}", options);
            too_large_min_greedy_a_or_bc_rep.should_search_fail("aabcabcabcbcaa");
        }
    }

    {
        test_regex nongreedy_a_or_bc_star(&g_regexTester, "(a|bc)*?");
        nongreedy_a_or_bc_star.should_search_match("aabcabcabcbcaa", "");
    }

    {
        test_regex bounded_nongreedy_a_or_bc_rep(&g_regexTester, "(a|bc){5}?");
        bounded_nongreedy_a_or_bc_rep.should_search_match("aabcabcabcbcaa", "aabcabc");
    }

    {
        test_regex upper_bounded_nongreedy_a_or_bc_rep(&g_regexTester, "(a|bc){0,5}?");
        upper_bounded_nongreedy_a_or_bc_rep.should_search_match("aabcabcabcbcaa", "");
    }

    {
        test_regex lower_bounded_nongreedy_a_or_bc_rep(&g_regexTester, "(a|bc){4,1000}?");
        lower_bounded_nongreedy_a_or_bc_rep.should_search_match("aabcabcabcbcaa", "aabca");
    }

    {
        test_regex lower_and_upper_bounded_nongreedy_a_or_bc_rep(&g_regexTester, "(a|bc){2,5}?");
        lower_and_upper_bounded_nongreedy_a_or_bc_rep.should_search_match("aabcabcabcbcaa", "aa");
    }

    {
        test_regex too_large_min_nongreedy_a_or_bc_rep(&g_regexTester, "(a|bc){11,1000}?");
        too_large_min_nongreedy_a_or_bc_rep.should_search_fail("aabcabcabcbcaa");
    }
}

void test_gh_5865() {
    // GH-5865: <regex>: Remove capture extent vectors from stack frames
    // These tests check correct restoration of capturing groups
    // when backtracking over positive lookahead assertions that matched successfully.
    g_regexTester.should_capture("ab", "(?:(?=(.*))ab)*", "ab");
    g_regexTester.should_capture("abcd", "(?:(?=(.*))ab)*cd", "abcd");
    g_regexTester.should_capture("abab", "(?:(?=(.*))ab)*ab", "abab");
}

void test_gh_5918() {
    // GH-5918: Remove capture validity vectors from stack frames
    // These tests verify that reset capturing groups are restored correctly when backtracking.
    g_regexTester.should_match("ababa", R"((?:(a)(?:|b\1b))*)");
    g_regexTester.should_match("ababa", R"((?:(a)(?:|b\1b))*?)");
    g_regexTester.should_match("ababa", R"((?:(a)(?:|b\1b)){2})");
}

void test_gh_5939() {
    // GH-5939: Avoid stack growth in simple loops
    // This PR manipulates the stack while processing simple loops to avoid growing it.
    // The following tests verify that backtracking from such loops still works
    // and matches capturing groups even with these modifications to the stack.
    g_regexTester.should_match("abcdd", R"(([abc])*?abcd\1d)");

    g_regexTester.should_match("abb", R"((a)*ab\1b)");
    g_regexTester.should_match("abb", R"((a){0,1}ab\1b)");
    g_regexTester.should_not_match("abb", R"((a){1,1}ab\1b)");
    g_regexTester.should_not_match("abb", R"((a){1,2}ab\1b)");
    g_regexTester.should_match("aabab", R"((a){1,2}ab\1b)");
    g_regexTester.should_match("abcdab", R"((?:([abc])([abc]))*cd\1\2)");
    g_regexTester.should_match("abcdab", R"((?:([abc])([abc])){0,1}cd\1\2)");
    g_regexTester.should_match("abbacdba", R"((?:([abc])([abc]))*cd\1\2)");
    g_regexTester.should_match("abbacdab", R"((?:([abc])([abc]))*bacd\1\2)");
    g_regexTester.should_match("abbacd", R"((?:([abc])([abc]))*abbacd\1\2)");
    g_regexTester.should_match("abbacdba", R"((?:([abc])([abc]))+cd\1\2)");
    g_regexTester.should_match("abbacdab", R"((?:([abc])([abc]))+bacd\1\2)");
    g_regexTester.should_match("abbacdab", R"((?:([abc])([abc])){0,2}bacd\1\2)");
    g_regexTester.should_match("abbacdab", R"((?:([abc])([abc])){1,2}bacd\1\2)");
    g_regexTester.should_not_match("abbacdab", R"((?:([abc])([abc]))+abbacd\1\2)");
    g_regexTester.should_match("abbacdba", R"((?:([abc])([abc])){2,}cd\1\2)");
    g_regexTester.should_not_match("abbacdab", R"((?:([abc])([abc])){2,}bacd\1\2)");
    g_regexTester.should_not_match("abbacdab", R"((?:([abc])([abc])){2,}abbacd\1\2)");
    g_regexTester.should_match("abcbbacdba", R"((?:([abc])([abc])){2,}cd\1\2)");
    g_regexTester.should_match("abcbbacdcb", R"((?:([abc])([abc])){2,}bacd\1\2)");
    g_regexTester.should_not_match("abcbbacdab", R"((?:([abc])([abc])){2,}abbacd\1\2)");
}

void test_gh_5944() {
    // GH-5944: <regex>: Revising the stack and complexity limits

    // long strings should be matched successfully if the regex is simple
    g_regexTester.should_match(string(20000000, 'a'), "a+");

    // too much backtracking in complex regex expressions must result in a complexity exception
    try {
        regex re("a*[^b]*a*[^b]*a*[^b]*a*[^b]*a*[^b]*a*[^b]*");
        (void) regex_match("aaaaaaaaaaaaaaaaaaaaaaaaaaaaab", re);
        assert(false);
    } catch (const regex_error& ex) {
        assert(ex.code() == error_complexity);
    }
}

void test_gh_6022() {
    // GH-6022: Optimize matching of branchless loops
    g_regexTester.should_match("acddabb", R"((?:([ac])*d)*ab\1b)");
    g_regexTester.should_match("acdaadabab", R"((?:([ac])*d)*ab\1b)");
    g_regexTester.should_match("acddabcb", R"((?:([ac])*d)*dab\1b)");

    g_regexTester.should_match("addabb", R"((?:(a){0,1}d)*ab\1b)");
    g_regexTester.should_match("adadabab", R"((?:(a){0,1}d)*ab\1b)");
    g_regexTester.should_match("adadabb", R"((?:(a){0,1}d)*adadab\1b)");
    g_regexTester.should_not_match("adaddabab", R"((?:(a){0,1}d)*ab\1b)");
    g_regexTester.should_not_match("dabb", R"((?:(a){1,1}d)+ab\1b)");
    g_regexTester.should_not_match("addabb", R"((?:(a){1,2}d)+ab\1b)");
    g_regexTester.should_not_match("adaadabb", R"((?:(a){1,2}d)+ab\1b)");

    g_regexTester.should_match("bacabcdacdabbaddabbcdcdbc", R"((?:(?:([abc])([abc]))*d)+cd\1\2)");
    g_regexTester.should_not_match("bacabcdacdabbaddabbcdcdab", R"((?:(?:([abc])([abc]))*d)+dcd\1\2)");
    g_regexTester.should_not_match("bacabcdacdabbaddabbcdcdab", R"((?:(?:([abc])([abc]))*d)+bcdcd\1\2)");
    g_regexTester.should_match("bacabcdacdabbaddabbcdcd", R"((?:(?:([abc])([abc]))*d)*abbcdcd\1\2)");
    g_regexTester.should_match("bacabcdacdabbaddabbcdcdba", R"((?:(?:([abc])([abc]))*d)*dabbcdcd\1\2)");
    g_regexTester.should_not_match("bacabcdacdabbaddabbcdcdba", R"((?:(?:([abc])([abc]))*d)+ddabbcdcd\1\2)");
    g_regexTester.should_not_match("bacabcdacdabbaddabbcdcdab", R"((?:(?:([abc])([abc]))*d)+baddabbcdcd\1\2)");
    g_regexTester.should_match("bacabcdacdabbaddabbcdcdac", R"((?:(?:([abc])([abc]))*d)*abbaddabbcdcd\1\2)");
    g_regexTester.should_not_match("bacabcdacdabbaddabbcdcdac", R"((?:(?:([abc])([abc]))*d)*dabbaddabcdcd\1\2)");
    g_regexTester.should_match("bacabcdacdabbaddabbcdcdbc", R"((?:(?:([abc])([abc]))*d)*acdabbaddabbcdcd\1\2)");
    g_regexTester.should_not_match("bacabcdacdabbaddabbcdcdbc", R"((?:(?:([abc])([abc]))*d)*dacdabbaddabbcdcd\1\2)");
    g_regexTester.should_not_match("bacabcdacdabbaddabbcdcdca", R"((?:(?:([abc])([abc]))*d)*bcdacdabbaddabbcdcd\1\2)");
    g_regexTester.should_not_match(
        "bacabcdacdabbaddabbcdcdba", R"((?:(?:([abc])([abc]))*d)*cabcdacdabbaddabbcdcd\1\2)");
    g_regexTester.should_match("bacabcdacdabbaddabbcdcd", R"((?:(?:([abc])([abc]))*d)*bacabcdacdabbaddabbcdcd\1\2)");

    g_regexTester.should_match("abaaacaabaaaadab", R"((?:(a*)b(\1*)a*c)+aabaaaad\2b)");
}

void test_gh_6118() {
    // GH-6118: regex_search() sometimes incorrectly matches capturing groups
    // regex_search() failed to reset capture groups between match attempts.
    {
        test_regex re_matching_inbetween(&g_regexTester, "a|(b)c");
        re_matching_inbetween.should_search_match_capture_groups("ba", "a", match_default, {{-1, -1}});
    }

    {
        test_regex re_matching_at_end(&g_regexTester, "$|(b)c");
        re_matching_at_end.should_search_match_capture_groups("b", "", match_default, {{-1, -1}});
    }
}

void test_gh_6147() {
    // GH-6147: Implement small vector optimization for state frames
    //
    // This tests that the buffer doesn't contain uninitialized initial areas after several reallocations
    // by forcing the creation of a sufficiently big vector followed by full backtracking.
    g_regexTester.should_not_match(string(5000, 'a') + 'c', "(a|b)*");
}

void test_gh_6181() {
    // GH-6181: match_results are not filled correctly
    // when regex_match() and regex_search() are called on a default-constructed basic_regex

    const string input{"abc"};
    const regex empty_re{};
    {
        smatch captures;
        assert(!regex_match(input, captures, empty_re));
        assert(captures.ready());
        assert(captures.empty());
    }

    {
        smatch captures;
        assert(!regex_search(input, captures, empty_re));
        assert(captures.ready());
        assert(captures.empty());
    }

    const regex abc_re{"abc"};
    {
        smatch captures;
        assert(regex_match(input, captures, abc_re));
        assert(captures.ready());
        assert(captures.size() == 1);

        assert(!regex_match(input, captures, empty_re));
        assert(captures.ready());
        assert(captures.empty());
    }

    {
        smatch captures;
        assert(regex_search(input, captures, abc_re));
        assert(captures.ready());
        assert(captures.size() == 1);

        assert(!regex_search(input, captures, empty_re));
        assert(captures.ready());
        assert(captures.empty());
    }
}

void test_gh_6189() {
    // GH-6189: Optimize skip heuristic for searches of patterns with initial dot wildcards
    test_regex re(&g_regexTester, ".abc");
    re.should_search_match("dabc", "dabc");
    re.should_search_match("dabcdddd", "dabc");
    re.should_search_match("ddabc", "dabc");
    re.should_search_match("ddabcdddd", "dabc");
    re.should_search_match("ddddddddddddddddabcdddddddddddd", "dabc");
    re.should_search_match("ddddddddddddddddddddddddabc", "dabc");
    re.should_search_match("ddabcddd", "dabc");
    re.should_search_fail("abcddddd");
    re.should_search_fail("ddddddddddd\nabcdddddddddd");
    re.should_search_fail("d");
}

void test_gh_6191() {
    // GH-6191: Optimize searches for patterns with initial branching
    // We must check that we handle matches near search window boundaries correctly.

    {
        const test_regex test_alt_re(&g_regexTester, "abcdef|uvwxyz");
        test_alt_re.should_search_match("abcdef", "abcdef");
        test_alt_re.should_search_match("uvwxyz", "uvwxyz");
        test_alt_re.should_search_match("hhabcdef", "abcdef");
        test_alt_re.should_search_match("hhuvwxyz", "uvwxyz");
        test_alt_re.should_search_match("hhhhhuvwxyzhhhhhabcdefhhhhh", "uvwxyz");
        for (size_t prefix_size = 510; prefix_size < 516; ++prefix_size) {
            const string prefix(prefix_size, 'h');
            test_alt_re.should_search_match(prefix + "abcdef", "abcdef");
            test_alt_re.should_search_match(prefix + "uvwxyz", "uvwxyz");
            test_alt_re.should_search_match(prefix + "abcdefhhhhhhhuvwxyz", "abcdef");
            test_alt_re.should_search_match(prefix + "uvwxyzhhhhhhhabcdef", "uvwxyz");
            test_alt_re.should_search_match(prefix + "abcdefhhhhhhhuvwxyzhhhh", "abcdef");
            test_alt_re.should_search_match(prefix + "uvwxyzhhhhhhhabcdefhhhh", "uvwxyz");
        }
    }

    {
        const test_regex optional_prefix_re(&g_regexTester, "(abc)?def");
        optional_prefix_re.should_search_match("abcdef", "abcdef");
        optional_prefix_re.should_search_match("def", "def");
        optional_prefix_re.should_search_match("hhabcdef", "abcdef");
        optional_prefix_re.should_search_match("hhdef", "def");
        optional_prefix_re.should_search_match("hhhhabcdefhhhhdefhhh", "abcdef");
        optional_prefix_re.should_search_match("hhhdefhhhhabcdefhhh", "def");
        for (size_t prefix_size = 510; prefix_size < 516; ++prefix_size) {
            const string prefix(prefix_size, 'h');
            optional_prefix_re.should_search_match(prefix + "abcdef", "abcdef");
            optional_prefix_re.should_search_match(prefix + "def", "def");
            optional_prefix_re.should_search_match(prefix + "abcdefhhhhhhhdef", "abcdef");
            optional_prefix_re.should_search_match(prefix + "defhhhhhhhabcdef", "def");
        }
    }

    // test bidirectional iterators
    {
        const regex alt_re("abcdef|uvwxyz");
        const string suffix = "abcdefhhhhhhhuvwxyz";
        list<char> input(509, 'h');
        input.insert(input.end(), suffix.begin(), suffix.end());

        for (size_t prefixes_to_test = 0; prefixes_to_test < 6; ++prefixes_to_test) {
            input.push_front('h');
            match_results<list<char>::const_iterator> results;
            assert(regex_search(input.cbegin(), input.cend(), results, alt_re));
            assert(string(results[0].first, results[0].second) == "abcdef");
        }
    }
}

void test_gh_6249() {
    // GH-6249: Avoid generating empty groups when parsing empty alternatives
    for (const string re : {"|a|b", "a||b", "a|b|"}) {
        g_regexTester.should_match("a", re);
        g_regexTester.should_match("b", re);
        g_regexTester.should_match("", re);
        g_regexTester.should_not_match("c", re);
        g_regexTester.should_not_match("ab", re);
    }

    for (const string re : {"(?:|a|b)c", "(?:a||b)c", "(?:a|b|)c"}) {
        g_regexTester.should_match("ac", re);
        g_regexTester.should_match("bc", re);
        g_regexTester.should_match("c", re);
        g_regexTester.should_not_match("", re);
        g_regexTester.should_not_match("a", re);
        g_regexTester.should_not_match("b", re);
        g_regexTester.should_not_match("abc", re);
    }
}

void test_gh_6262() {
    // GH-6262: Remove match mode _Skip_zero_length
    // Check that replacement with internal match mode _Match_not_null in regex_iterator behaves equivalently

    const char* const input = "aab";

    {
        const regex re{"^|b"};
        {
            cregex_iterator it1{input + 2, input + 3, re};
            cregex_iterator it2{input + 2, input + 3, re, match_prev_avail};
            ++it1;
            assert(it1 != it2);
        }

        {
            cregex_iterator it1{input + 1, input + 3, re};
            cregex_iterator it2{input + 1, input + 3, re, match_prev_avail};
            ++it1;
            assert(it1 == it2);
        }
    }

    {
        const regex re2{"^a|b"};
        {
            cregex_iterator it1{input + 1, input + 3, re2};
            cregex_iterator it2{input + 1, input + 3, re2, match_prev_avail};
            ++it1;
            assert(it1 == it2);
        }
    }
}

void test_gh_6267() {
    // GH-6267: Avoid generating empty groups when parsing `?` quantifiers
    for (const string re : {"a?", "a??"}) {
        g_regexTester.should_match("a", re);
        g_regexTester.should_match("", re);
    }

    {
        test_regex re(&g_regexTester, "a?");
        re.should_search_match("a", "a");
    }

    {
        test_regex re(&g_regexTester, "a??");
        re.should_search_match("a", "");
    }
}

void test_gh_6289() {
    // GH-6289 <regex>: Emit only complete _N_str nodes during NFA construction
    g_regexTester.should_match("ab", "ab");
    g_regexTester.should_not_match("", "ab");
    g_regexTester.should_match("\na", "\n^a", multiline);
    g_regexTester.should_match("a\nb", "a$\nb", multiline);
    g_regexTester.should_match("a ", R"(a\b )");
    g_regexTester.should_match("ab", R"(a\Bb)");
    g_regexTester.should_match("ab", "a.");
    g_regexTester.should_match("ab", "a[b]");
    g_regexTester.should_match("a", "a(?:b)*");
    g_regexTester.should_match("ab", "a(?:b)*");
    g_regexTester.should_match("abb", "a(?:b)*");
    g_regexTester.should_match("abc", "a(?=b)..");
    g_regexTester.should_not_match("aab", "a(?=b)..");
    g_regexTester.should_capture("a", "a(b)*", "");
    g_regexTester.should_capture("ab", "a(b)*", "b");
    g_regexTester.should_capture("abb", "a(b)*", "b");
    g_regexTester.should_match("aba", R"((a)b\1)");
    g_regexTester.should_match("a", "a|b|c");
    g_regexTester.should_match("b", "a|b|c");
    g_regexTester.should_match("c", "a|b|c");
    g_regexTester.should_not_match("ab", "a|b|c");
    g_regexTester.should_not_match("bc", "a|b|c");
    g_regexTester.should_not_match("abc", "a|b|c");
}

void test_gh_6359() {
    // GH-6359: Avoid generating group nodes for non-capturing groups
    g_regexTester.should_match("abc", "ab*c");
    g_regexTester.should_match("abbbbc", "ab*c");
    g_regexTester.should_match("ac", "ab*c");
    g_regexTester.should_not_match("", "ab*c");
    g_regexTester.should_not_match("a", "ab*c");
    g_regexTester.should_not_match("c", "ab*c");

    g_regexTester.should_match("abcd", "a(?:bc)*d");
    g_regexTester.should_match("abcbcd", "a(?:bc)*d");
    g_regexTester.should_match("ad", "a(?:bc)*d");
    g_regexTester.should_not_match("", "a(?:bc)*d");
    g_regexTester.should_not_match("a", "a(?:bc)*d");
    g_regexTester.should_not_match("d", "a(?:bc)*d");
    g_regexTester.should_not_match("abccd", "a(?:bc)*d");

    g_regexTester.should_capture("ad", "a(bc)*d", "");
    g_regexTester.should_not_match("", "a(bc)*d");
    g_regexTester.should_not_match("a", "a(bc)*d");
    g_regexTester.should_not_match("d", "a(bc)*d");
    g_regexTester.should_not_match("abccd", "a(bc)*d");

    {
        test_regex re_with_capture_group{&g_regexTester, "^a(bc)*d$"};
        re_with_capture_group.should_search_match_capture_groups("abcd", "abcd", match_default, {{1, 3}});
        re_with_capture_group.should_search_match_capture_groups("abcbcd", "abcbcd", match_default, {{3, 5}});
    }

    g_regexTester.should_match("abcbcd", "a(?:(?:bc)+){2}d");
    g_regexTester.should_match("abcbcbcbcd", "a(?:(?:bc)+){2}d");
    g_regexTester.should_not_match("ad", "a(?:(?:bc)+){2}d");
    g_regexTester.should_not_match("", "a(?:(?:bc)+){2}d");
    g_regexTester.should_not_match("a", "a(?:(?:bc)+){2}d");
    g_regexTester.should_not_match("d", "a(?:(?:bc)+){2}d");
    g_regexTester.should_not_match("abcd", "a(?:(?:bc)+){2}d");
    g_regexTester.should_not_match("abcbc", "a(?:(?:bc)+){2}d");
    g_regexTester.should_not_match("bcbcd", "a(?:(?:bc)+){2}d");
    g_regexTester.should_match("abcd", "a(?:(?:bc)*){2}d");

    g_regexTester.should_match("bca", "(?:bc)+a+");
    g_regexTester.should_match("bcbcaa", "(?:bc)+a+");
    g_regexTester.should_not_match("bcabca", "(?:bc)+a+");

    g_regexTester.should_capture("a", "(?:(?=(a)))?a", "");
}

void test_gh_6423() {
    // GH-6423: Unwrap iterators in `match_results` overloads
    // Test that all regex_match and regex_search overloads still compile and work in principle
    const regex re("a((bc)*d)e");
    {
        cmatch cm;
        const char* const input = "abcbcde";
        const char* const last  = input + char_traits<char>::length(input);
        assert(regex_match(input, re));
        assert(regex_match(input, cm, re));
        assert(cm.ready());
        assert(cm.size() == 3);
        assert(cm[0].matched);
        assert(cm[0].first == input);
        assert(cm[0].second == last);
        assert(cm.position(0) == 0);
        assert(cm[1].matched);
        assert(cm[1].first == input + 1);
        assert(cm[1].second == input + 6);
        assert(cm.position(1) == 1);
        assert(cm[2].matched);
        assert(cm[2].first == input + 3);
        assert(cm[2].second == input + 5);
        assert(cm.position(2) == 3);
        assert(!cm.prefix().matched);
        assert(cm.prefix().first == input);
        assert(cm.prefix().second == input);
        assert(!cm.suffix().matched);
        assert(cm.suffix().first == last);
        assert(cm.suffix().second == last);
    }

    {
        smatch sm;
        const string input = "abcbcde";
        assert(regex_match(input, re));
        assert(regex_match(input, sm, re));
        assert(sm.ready());
        assert(sm.size() == 3);
        assert(sm[0].matched);
        assert(sm[0].first == input.begin());
        assert(sm[0].second == input.end());
        assert(sm.position(0) == 0);
        assert(sm[1].matched);
        assert(sm[1].first == input.begin() + 1);
        assert(sm[1].second == input.begin() + 6);
        assert(sm.position(1) == 1);
        assert(sm[2].matched);
        assert(sm[2].first == input.begin() + 3);
        assert(sm[2].second == input.begin() + 5);
        assert(sm.position(2) == 3);
        assert(!sm.prefix().matched);
        assert(sm.prefix().first == input.begin());
        assert(sm.prefix().second == input.begin());
        assert(!sm.suffix().matched);
        assert(sm.suffix().first == input.end());
        assert(sm.suffix().second == input.end());
    }

    {
        match_results<vector<char>::const_iterator> vm;
        const vector<char> input = {'a', 'b', 'c', 'b', 'c', 'd', 'e'};
        assert(regex_match(input.begin(), input.end(), re));
        assert(regex_match(input.begin(), input.end(), vm, re));
        assert(vm.ready());
        assert(vm.size() == 3);
        assert(vm[0].matched);
        assert(vm[0].first == input.begin());
        assert(vm[0].second == input.end());
        assert(vm.position(0) == 0);
        assert(vm[1].matched);
        assert(vm[1].first == input.begin() + 1);
        assert(vm[1].second == input.begin() + 6);
        assert(vm.position(1) == 1);
        assert(vm[2].matched);
        assert(vm[2].first == input.begin() + 3);
        assert(vm[2].second == input.begin() + 5);
        assert(vm.position(2) == 3);
        assert(!vm.prefix().matched);
        assert(vm.prefix().first == input.begin());
        assert(vm.prefix().second == input.begin());
        assert(!vm.suffix().matched);
        assert(vm.suffix().first == input.end());
        assert(vm.suffix().second == input.end());
    }

    {
        cmatch cm;
        const char* const input = "xyzabcbcdezyx";
        const char* const last  = input + char_traits<char>::length(input);
        assert(regex_search(input, re));
        assert(regex_search(input, cm, re));
        assert(cm.ready());
        assert(cm.size() == 3);
        assert(cm[0].matched);
        assert(cm[0].first == input + 3);
        assert(cm[0].second == last - 3);
        assert(cm.position(0) == 3);
        assert(cm[1].matched);
        assert(cm[1].first == input + 4);
        assert(cm[1].second == input + 9);
        assert(cm.position(1) == 4);
        assert(cm[2].matched);
        assert(cm[2].first == input + 6);
        assert(cm[2].second == input + 8);
        assert(cm.prefix().matched);
        assert(cm.prefix().first == input);
        assert(cm.prefix().second == input + 3);
        assert(cm.suffix().matched);
        assert(cm.suffix().first == last - 3);
        assert(cm.suffix().second == last);
    }

    {
        smatch sm;
        const string input = "xyzabcbcdezyx";
        assert(regex_search(input, re));
        assert(regex_search(input, sm, re));
        assert(sm.ready());
        assert(sm.size() == 3);
        assert(sm[0].matched);
        assert(sm[0].first == input.begin() + 3);
        assert(sm[0].second == input.end() - 3);
        assert(sm.position(0) == 3);
        assert(sm[1].matched);
        assert(sm[1].first == input.begin() + 4);
        assert(sm[1].second == input.begin() + 9);
        assert(sm.position(1) == 4);
        assert(sm[2].matched);
        assert(sm[2].first == input.begin() + 6);
        assert(sm[2].second == input.begin() + 8);
        assert(sm.position(2) == 6);
        assert(sm.prefix().matched);
        assert(sm.prefix().first == input.begin());
        assert(sm.prefix().second == input.begin() + 3);
        assert(sm.suffix().matched);
        assert(sm.suffix().first == input.end() - 3);
        assert(sm.suffix().second == input.end());
    }

    {
        match_results<vector<char>::const_iterator> vm;
        const vector<char> input = {'x', 'y', 'z', 'a', 'b', 'c', 'b', 'c', 'd', 'e', 'z', 'y', 'x'};
        assert(regex_search(input.begin(), input.end(), re));
        assert(regex_search(input.begin(), input.end(), vm, re));
        assert(vm.ready());
        assert(vm.size() == 3);
        assert(vm[0].matched);
        assert(vm[0].first == input.begin() + 3);
        assert(vm[0].second == input.end() - 3);
        assert(vm.position(0) == 3);
        assert(vm[1].matched);
        assert(vm[1].first == input.begin() + 4);
        assert(vm[1].second == input.begin() + 9);
        assert(vm.position(1) == 4);
        assert(vm[2].matched);
        assert(vm[2].first == input.begin() + 6);
        assert(vm[2].second == input.begin() + 8);
        assert(vm.position(2) == 6);
        assert(vm.prefix().matched);
        assert(vm.prefix().first == input.begin());
        assert(vm.prefix().second == input.begin() + 3);
        assert(vm.suffix().matched);
        assert(vm.suffix().first == input.end() - 3);
        assert(vm.suffix().second == input.end());
    }
}

void test_gh_6452() {
    // GH-6452: regex_search() throws regex_error(error_complexity) with an unwisely written pattern
    //
    // This is resolved by implementing an optimization for patterns with a leading loop of fixed length 1.
    // The tests check that the optimization is engaged (by making sure that no complexity error is thrown anymore)
    // and that the results are correct when searching for patterns that should and should not trigger the optimization.

    {
        const string line = "Router Stats: total_nets_routed: 113175 "
                            "total_connections_routed: 437370 "
                            "total_WOOF_pushes: 313639277 "
                            "total_heap_pops: 35866777 "
                            "total_internal_heap_pushes: 0 "
                            "total_internal_heap_pops: 0 "
                            "total_external_heap_pushes: 313639277 "
                            "total_external_heap_pops: 35866777 "
                            "total_external_SOURCE_pushes: 379297 "
                            "total_external_SOURCE_pops: 379297 "
                            "total_internal_SOURCE_pushes: 0 "
                            "total_internal_SOURCE_pops: 0 "
                            "rt_node_SOURCE_pushes: 379297 "
                            "rt_node_SOURCE_high_fanout_pushes: 3797 "
                            "rt_node_SOURCE_entire_tree_pushes: 375500 "
                            "total_external_SINK_pushes: 3488243 "
                            "total_external_SINK_pops: 3260194 "
                            "total_internal_SINK_pushes: 0 "
                            "total_internal_SINK_pops: 0 "
                            "rt_node_SINK_pushes: 0 "
                            "rt_node_SINK_high_fanout_pushes: 0 "
                            "rt_node_SINK_entire_tree_pushes: 0 "
                            "total_external_IPIN_pushes: 5501600 "
                            "total_external_IPIN_pops: 3585046 "
                            "total_internal_IPIN_pushes: 0 "
                            "total_internal_IPIN_pops: 0 "
                            "rt_node_IPIN_pushes: 0 "
                            "rt_node_IPIN_high_fanout_pushes: 0 "
                            "rt_node_IPIN_entire_tree_pushes: 0 "
                            "total_external_OPIN_pushes: 14718566 "
                            "total_external_OPIN_pops: 8542877 "
                            "total_internal_OPIN_pushes: 0 "
                            "total_internal_OPIN_pops: 0 "
                            "rt_node_OPIN_pushes: 342094 "
                            "rt_node_OPIN_high_fanout_pushes: 8165 "
                            "rt_node_OPIN_entire_tree_pushes: 333929 "
                            "total_external_CHANX_pushes: 143852606 "
                            "total_external_CHANX_pops: 10396956 "
                            "total_internal_CHANX_pushes: 0 "
                            "total_internal_CHANX_pops: 0 "
                            "rt_node_CHANX_pushes: 2213020 "
                            "rt_node_CHANX_high_fanout_pushes: 482509 "
                            "rt_node_CHANX_entire_tree_pushes: 1730511 "
                            "total_external_CHANY_pushes: 145698965 "
                            "total_external_CHANY_pops: 9702407 "
                            "total_internal_CHANY_pushes: 0 "
                            "total_internal_CHANY_pops: 0 "
                            "rt_node_CHANY_pushes: 2442282 "
                            "rt_node_CHANY_high_fanout_pushes: 589528 "
                            "rt_node_CHANY_entire_tree_pushes: 1852754 "
                            "total_number_of_adding_all_rt: 8814821 "
                            "total_number_of_adding_high_fanout_rt: 62167 "
                            "total_number_of_adding_all_rt_from_calling_high_fanout_rt: 41981 ";

        for (const string pattern : {R"(.*total_heap_pushes\s*:\s*(\d+) .*)", R"(.*?total_heap_pushes\s*:\s*(\d+) .*)",
                 R"(((?!<).)*total_heap_pushes\s*:\s*(\d+) .*)", R"(((?!<).)*?total_heap_pushes\s*:\s*(\d+) .*)"}) {
            test_regex re(&g_regexTester, pattern);
            re.should_search_fail(line);
        }
    }

    {
        const string input(100000, 'a');
        for (const string pattern :
            {".*b", ".*?b", "((?!c).)*b", "((?!c).)*?b", "((?!c)a){100001,}b", "((?!c)a){100001,}?b"}) {
            test_regex re(&g_regexTester, pattern);
            re.should_search_fail(input);
        }
    }

    {
        const string input    = "aaaaaab";
        const string expected = "aaaaab";
        for (const string pattern :
            {"a{2,5}b", "(?:(?!c)a){2,5}b", "a{2,5}?b", "(?:(?!c)a){2,5}?b", "(?:c*a){2,5}b", "(?:c*a){2,5}?b"}) {
            test_regex re(&g_regexTester, pattern);
            re.should_search_match(input, expected);
        }

        for (const string pattern : {"(a{2,5})b", "(a{2,5}?)b"}) {
            test_regex re(&g_regexTester, pattern);
            re.should_search_match_capture_groups(input, expected, match_default, {{1, 6}});
        }

        for (const string pattern : {"((a){2,5})b", "(((?!c)a){2,5})b", "((a){2,5}?)b", "(((?!c)a){2,5}?)b",
                 "((c*a){2,5})b", "((c*a){2,5}?)b"}) {
            test_regex re(&g_regexTester, pattern);
            re.should_search_match_capture_groups(input, expected, match_default, {{1, 6}, {5, 6}});
        }
    }

    {
        for (const string pattern :
            {"a{3,5}b", "(?:(?!c)a){3,5}b", "a{3,5}?b", "(?:(?!c)a){3,5}?b", "(?:c*a){3,5}b", "(?:c*a){3,5}?b"}) {
            test_regex re(&g_regexTester, pattern);
            re.should_search_match("aabaaaaxaaaaaaxaaaabaaab", "aaaab");
            re.should_search_match("xaabaaaaxaaaaaaxaaaaaabaaab", "aaaaab");
        }
    }

    {
        test_regex re(&g_regexTester, R"((a*b)\1)");
        re.should_search_match("aaaaabaaab", "aaabaaab");
    }

    {
        test_regex re(&g_regexTester, R"((a)*b\1c)");
        re.should_search_match("abc", "bc");
    }

    {
        test_regex re(&g_regexTester, R"((?=(aaaaaab|aaab))a*b\1)");
        re.should_search_match("aaaaaaaabaaab", "aaabaaab");
    }

    {
        test_regex re(&g_regexTester, "a*b|aaac");
        re.should_search_match("aaaaac", "aaac");
    }

    for (const string pattern : {"ca*b", ".a*b", "[cde]a*b"}) {
        test_regex re(&g_regexTester, pattern);
        re.should_search_match("caaacaaaab", "caaaab");
    }

    for (const string pattern : {"...a*b", "aaca*b", "[acde][acde][acde]a*b"}) {
        test_regex re(&g_regexTester, pattern);
        re.should_search_match("caaacaaaab", "aacaaaab");
    }

    for (const string pattern :
        {"(?:aa)*b", "(?:aa)*?b", "(aa)*b", "(aa)*?b", "((?!c)aa)*b", "((?!c)aa)*?b", "(c*aa)*b", "(c*aa)*?b"}) {
        test_regex re(&g_regexTester, pattern);
        re.should_search_match("aaaaab", "aaaab");
    }

    {
        test_regex re(&g_regexTester, "(?!x)a{2,3}b");
        re.should_search_match("aaaab", "aaab");
    }
}

void test_gh_6464() {
    // GH-6464: Accelerate greedy loops over fixed strings

    // There is already test coverage for the new optimization in test_gh_5790().
    // But as a result, we lose test coverage for greedy simple loops not subject to this optimization.
    // This restores the test coverage for unoptimized greedy simple loops.
    g_regexTester.should_not_match("", "(?:a[bc])+");
    g_regexTester.should_match("d", "(?:a[bc]){0}d");
    g_regexTester.should_not_match("abd", "(?:a[bc]){0}d");
    g_regexTester.should_match("abd", "(?:a[bc]){0,1}d");
    g_regexTester.should_not_match("abacd", "(?:a[bc]){0,1}d");
    g_regexTester.should_match("abacd", "(?:a[bc]){0,2}d");
    g_regexTester.should_match("abacd", "(?:a[bc]){1,2}d");
    g_regexTester.should_not_match("abacd", "(?:a[bc]){1}d");
    g_regexTester.should_not_match("abacabd", "(?:a[bc]){1,2}d");
    g_regexTester.should_match("abacabd", "(?:a[bc]){1,3}d");

    for (syntax_option_type options : {ECMAScript | nosubs, extended | nosubs}) {
        {
            test_regex greedy_abc_star(&g_regexTester, "(a[bc])*", options | regex_constants::nosubs);
            greedy_abc_star.should_search_match("abacababacacababacab", "abacababacacababacab");
        }

        {
            test_regex bounded_greedy_abc_rep(&g_regexTester, "(a[bc]){5}", options);
            bounded_greedy_abc_rep.should_search_match("abacababacacababacab", "abacababac");
        }

        {
            test_regex upper_bounded_greedy_abc_rep(&g_regexTester, "(a[bc]){0,5}", options);
            upper_bounded_greedy_abc_rep.should_search_match("abacababacacababacab", "abacababac");
        }

        {
            test_regex lower_bounded_greedy_abc_rep(&g_regexTester, "(a[bc]){4,1000}", options);
            lower_bounded_greedy_abc_rep.should_search_match("abacababacacababacab", "abacababacacababacab");
        }

        {
            test_regex lower_and_upper_bounded_greedy_abc_rep(&g_regexTester, "(a[bc]){2,5}", options);
            lower_and_upper_bounded_greedy_abc_rep.should_search_match("abacababacacababacab", "abacababac");
        }

        {
            test_regex too_large_min_greedy_abc_rep(&g_regexTester, "(a[bc]){11,1000}", options);
            too_large_min_greedy_abc_rep.should_search_fail("abacababacacababacab");
        }
    }
}

void test_gh_6475() {
    // GH-6475: Accelerate greedy wildcard loops
    for (syntax_option_type options : {ECMAScript, extended}) {
        g_regexTester.should_not_match("", ".+", options);
        g_regexTester.should_match("a", ".+", options);
        g_regexTester.should_match("b", ".{0}b", options);
        g_regexTester.should_not_match("ab", ".{0}b", options);
        g_regexTester.should_match("ab", ".{0,1}b", options);
        g_regexTester.should_not_match("aab", ".{0,1}b", options);
        g_regexTester.should_match("aab", ".{0,2}b", options);
        g_regexTester.should_match("aab", ".{1,2}b", options);
        g_regexTester.should_not_match("aab", ".{1}b", options);
        g_regexTester.should_not_match("aaab", ".{1,2}b", options);
        g_regexTester.should_match("aaab", ".{1,3}b", options);
        g_regexTester.should_not_match("ab", ".{2,}b", options);
        g_regexTester.should_match("aab", ".{2,}b", options);
        g_regexTester.should_match("aaab", ".{2,}b", options);

        for (int i = numeric_limits<char>::min(); i <= numeric_limits<char>::max(); ++i) {
            const auto c = static_cast<char>(i);
            if (c != '\0' && c != '\r' && c != '\n') {
                g_regexTester.should_match(string(1u, c), ".*", options);
            }
        }

        {
            test_regex greedy_dot_star(&g_regexTester, ".*", options);
            greedy_dot_star.should_search_match("aaaaaaaaaa", "aaaaaaaaaa");
        }

        {
            test_regex bounded_greedy_dot_rep(&g_regexTester, ".{5}", options);
            bounded_greedy_dot_rep.should_search_match("aaaaaaaaaa", "aaaaa");
        }

        {
            test_regex upper_bounded_greedy_dot_rep(&g_regexTester, ".{0,5}", options);
            upper_bounded_greedy_dot_rep.should_search_match("aaaaaaaaaa", "aaaaa");
        }

        {
            test_regex lower_bounded_greedy_dot_rep(&g_regexTester, ".{4,1000}", options);
            lower_bounded_greedy_dot_rep.should_search_match("aaaaaaaaaa", "aaaaaaaaaa");
        }

        {
            test_regex lower_bounded_and_upper_unlimited_greedy_dot_rep(&g_regexTester, ".{4,}", options);
            lower_bounded_and_upper_unlimited_greedy_dot_rep.should_search_match("aaaaaaaaaa", "aaaaaaaaaa");
        }

        {
            test_regex lower_and_upper_bounded_greedy_dot_rep(&g_regexTester, ".{2,5}", options);
            lower_and_upper_bounded_greedy_dot_rep.should_search_match("aaaaaaaaaa", "aaaaa");
        }

        {
            test_regex too_large_min_greedy_dot_rep(&g_regexTester, ".{11,1000}", options);
            too_large_min_greedy_dot_rep.should_search_fail("aaaaaaaaaa");
        }
    }

    g_regexTester.should_not_match("aaa\r", ".*");
    g_regexTester.should_not_match("aaa\n", ".*");
    g_regexTester.should_match("aaa" + string(1u, '\0'), ".*");

    {
        test_wregex greedy_dot_star_ecma(&g_regexTester, L"^.*$");
        greedy_dot_star_ecma.should_search_fail(L"aaa\r");
        greedy_dot_star_ecma.should_search_fail(L"aaa\n");
        greedy_dot_star_ecma.should_search_fail(L"aaa\u2028"); // U+2028 LINE SEPARATOR
        greedy_dot_star_ecma.should_search_fail(L"aaa\u2029"); // U+2029 PARAGRAPH SEPARATOR
        greedy_dot_star_ecma.should_search_match(L"aaa" + wstring(1u, '\0'), L"aaa" + wstring(1u, '\0'));
    }


    g_regexTester.should_match("aaa\r", ".*", extended);
    g_regexTester.should_match("aaa\n", ".*", extended);
    g_regexTester.should_not_match("aaa" + string(1u, '\0'), ".*", extended);

    {
        test_wregex greedy_dot_star_extended(&g_regexTester, L"^.*$", extended);
        greedy_dot_star_extended.should_search_match(L"aaa\r", L"aaa\r");
        greedy_dot_star_extended.should_search_match(L"aaa\n", L"aaa\n");
        greedy_dot_star_extended.should_search_match(L"aaa\u2028", L"aaa\u2028"); // U+2028 LINE SEPARATOR
        greedy_dot_star_extended.should_search_match(L"aaa\u2029", L"aaa\u2029"); // U+2029 PARAGRAPH SEPARATOR
        greedy_dot_star_extended.should_search_fail(L"aaa" + wstring(1u, '\0'));
    }
}

void test_gh_6480() {
    // GH-6480: regex_replace() implementation divergence for zero-length matches at the end
    // regex_replace() should replace final zero-length match at the end of the input string
    g_regexTester.should_replace_to("", "a?", "X", match_default, "X");
    g_regexTester.should_replace_to("a", "a?", "X", match_default, "XX");
    g_regexTester.should_replace_to("bab", "b*", "X", match_default, "XXaXX");
    g_regexTester.should_replace_to("bbabb", "b*", "X", match_default, "XXaXX");
    g_regexTester.should_replace_to("bab", "b+", "X", match_default, "XaX");
    g_regexTester.should_replace_to("bbabb", "b+", "X", match_default, "XaX");
    g_regexTester.should_replace_to("bbabb", "b*$", "X", match_default, "bbaXX");
    g_regexTester.should_replace_to("aaabbb", "b*$", "X", match_default, "aaaXX");
}

void test_gh_6499() {
    // GH-6499: Accelerate greedy single-character loops
    //
    // There are existing tests for single-character loops
    // in default or collate mode in test_gh_5790().
    // But we lose coverage of existing code
    // for greedy multi-character loops as a result,
    // so add additional test coverage for multi-character loops.
    // Also add coverage for single-character loops in icase mode.
    for (const auto options : {ECMAScript, regex_constants::collate}) {
        g_regexTester.should_not_match("", "(?:aa)+", options);
        g_regexTester.should_not_match("a", "(?:aa)+", options);
        g_regexTester.should_match("aa", "(?:aa)+", options);
        g_regexTester.should_match("c", "(?:aa){0}c", options);
        g_regexTester.should_match("aaaaaa", "(?:aa)*", options);
        g_regexTester.should_not_match("aaaaa", "(?:aa)*", options);
        g_regexTester.should_not_match("aaaaaaac", "(?:aa)*", options);
        g_regexTester.should_not_match("aaaaaaaac", "(?:aa)*", options);

        g_regexTester.should_not_match("aac", "(?:aa){0}c", options);
        g_regexTester.should_match("aac", "(?:aa){0,1}c", options);
        g_regexTester.should_not_match("aaaac", "(?:aa){0,1}c", options);
        g_regexTester.should_match("aaaac", "(?:aa){0,2}c", options);
        g_regexTester.should_match("aaaac", "(?:aa){1,2}c", options);
        g_regexTester.should_not_match("aaaac", "(?:aa){1}c", options);
        g_regexTester.should_not_match("aaaaac", "(?:aa){1,2}c", options);
        g_regexTester.should_match("aaaaaac", "(?:aa){1,3}c", options);
        g_regexTester.should_not_match("aac", "(?:aa){2,}c", options);
        g_regexTester.should_not_match("aaac", "(?:aa){2,}c", options);
        g_regexTester.should_match("aaaac", "(?:aa){2,}c", options);
        g_regexTester.should_not_match("aaaaac", "(?:aa){2,}c", options);
        g_regexTester.should_match("aaaaaac", "(?:aa){2,}c", options);

        g_regexTester.should_not_match("", "(?:ab)+", options);
        g_regexTester.should_not_match("a", "(?:ab)+", options);
        g_regexTester.should_match("ab", "(?:ab)+", options);
        g_regexTester.should_match("c", "(?:ab){0}c", options);
        g_regexTester.should_match("ababab", "(?:ab)*", options);
        g_regexTester.should_not_match("ababa", "(?:ab)*", options);
        g_regexTester.should_not_match("ababaa", "(?:ab)*", options);
        g_regexTester.should_not_match("abababac", "(?:ab)*", options);
        g_regexTester.should_not_match("ababababc", "(?:ab)*", options);

        g_regexTester.should_not_match("abc", "(?:ab){0}c", options);
        g_regexTester.should_match("abc", "(?:ab){0,1}c", options);
        g_regexTester.should_not_match("ababc", "(?:ab){0,1}c", options);
        g_regexTester.should_match("ababc", "(?:ab){0,2}c", options);
        g_regexTester.should_match("ababc", "(?:ab){1,2}c", options);
        g_regexTester.should_not_match("ababc", "(?:ab){1}c", options);
        g_regexTester.should_not_match("ababac", "(?:ab){1,2}c", options);
        g_regexTester.should_match("abababc", "(?:ab){1,3}c", options);
        g_regexTester.should_not_match("abc", "(?:ab){2,}c", options);
        g_regexTester.should_not_match("abac", "(?:ab){2,}c", options);
        g_regexTester.should_match("ababc", "(?:ab){2,}c", options);
        g_regexTester.should_not_match("ababac", "(?:ab){2,}c", options);
        g_regexTester.should_match("abababc", "(?:ab){2,}c", options);
    }

    for (const syntax_option_type options :
        {ECMAScript | nosubs, extended | nosubs, regex_constants::collate | nosubs}) {
        {
            test_regex greedy_aa_star(&g_regexTester, "(aa)*", options);
            greedy_aa_star.should_search_match("aaaaaaaaaa", "aaaaaaaaaa");
            greedy_aa_star.should_search_match("aaaaaaaaa", "aaaaaaaa");
        }

        {
            test_regex greedy_ab_plus(&g_regexTester, "(ab)+", options);
            greedy_ab_plus.should_search_match("abababababab", "abababababab");
            greedy_ab_plus.should_search_match("ababababababa", "abababababab");
            greedy_ab_plus.should_search_match("babababababab", "abababababab");
            greedy_ab_plus.should_search_match("aababababbab", "abababab");
            greedy_ab_plus.should_search_match("caababacababab", "abab");
        }

        {
            test_regex bounded_greedy_aa_rep(&g_regexTester, "(aa){5}", options);
            bounded_greedy_aa_rep.should_search_match("aaaaaaaaaaaaaaaaaaaa", "aaaaaaaaaa");
            bounded_greedy_aa_rep.should_search_fail("abaaaaaaaaabaaaaaaaa");
        }

        {
            test_regex bounded_greedy_ab_rep(&g_regexTester, "(ab){5}", options);
            bounded_greedy_ab_rep.should_search_match("ababababababab", "ababababab");
            bounded_greedy_ab_rep.should_search_fail("ababcabababcbababababac");
        }

        {
            test_regex upper_bounded_greedy_aa_rep(&g_regexTester, "(aa){0,5}", options);
            upper_bounded_greedy_aa_rep.should_search_match("aaaaaaaaaaaaaaaaaa", "aaaaaaaaaa");
            upper_bounded_greedy_aa_rep.should_search_match("aaaabaaaabaaaaaaa", "aaaa");
        }

        {
            test_regex upper_bounded_greedy_ab_rep(&g_regexTester, "(ab){0,5}", options);
            upper_bounded_greedy_ab_rep.should_search_match("ababaaabacababab", "abab");
            upper_bounded_greedy_ab_rep.should_search_match("abababababababababab", "ababababab");
            upper_bounded_greedy_ab_rep.should_search_match("bababab", "");
        }

        {
            test_regex lower_bounded_greedy_aa_rep(&g_regexTester, "(aa){4,1000}", options);
            lower_bounded_greedy_aa_rep.should_search_match("aaaaaaaaaa", "aaaaaaaaaa");
            lower_bounded_greedy_aa_rep.should_search_match("aaaaaaaaa", "aaaaaaaa");
            lower_bounded_greedy_aa_rep.should_search_fail("aaaaaaa");
        }

        {
            test_regex lower_bounded_greedy_ab_rep(&g_regexTester, "(ab){4,1000}", options);
            lower_bounded_greedy_ab_rep.should_search_match("aabababababacabababababab", "ababababab");
            lower_bounded_greedy_ab_rep.should_search_match("acaabababab", "abababab");
            lower_bounded_greedy_ab_rep.should_search_fail("acaabababa");
        }

        {
            test_regex lower_and_upper_bounded_greedy_aa_rep(&g_regexTester, "(aa){2,5}", options);
            lower_and_upper_bounded_greedy_aa_rep.should_search_match("abaaaaaaaaaaaaaa", "aaaaaaaaaa");
            lower_and_upper_bounded_greedy_aa_rep.should_search_match("abaaaa", "aaaa");
            lower_and_upper_bounded_greedy_aa_rep.should_search_fail("aaa");
        }

        {
            test_regex lower_and_upper_bounded_greedy_ab_rep(&g_regexTester, "(ab){2,5}", options);
            lower_and_upper_bounded_greedy_ab_rep.should_search_match("acaaababababababacabab", "ababababab");
            lower_and_upper_bounded_greedy_ab_rep.should_search_match("acababacababab", "abab");
            lower_and_upper_bounded_greedy_ab_rep.should_search_fail("abaa");
        }
    }

    g_regexTester.should_not_match("", "a+", icase);
    g_regexTester.should_match("a", "a+", icase);
    g_regexTester.should_match("A", "a+", icase);
    g_regexTester.should_match("AaAAaaAa", "a+", icase);
    g_regexTester.should_match("b", "a{0}b", icase);
    g_regexTester.should_not_match("ab", "a{0}b", icase);
    g_regexTester.should_not_match("Ab", "a{0}b", icase);
    g_regexTester.should_match("ab", "a{0,1}b", icase);
    g_regexTester.should_match("Ab", "a{0,1}b", icase);
    g_regexTester.should_not_match("aab", "a{0,1}b", icase);
    g_regexTester.should_not_match("AAb", "a{0,1}b", icase);
    g_regexTester.should_match("aab", "a{0,2}b", icase);
    g_regexTester.should_match("Aab", "a{0,2}b", icase);
    g_regexTester.should_match("aAb", "a{1,2}b", icase);
    g_regexTester.should_not_match("aab", "a{1}b", icase);
    g_regexTester.should_not_match("AAb", "a{1}b", icase);
    g_regexTester.should_not_match("aaab", "a{1,2}b", icase);
    g_regexTester.should_not_match("aAab", "a{1,2}b", icase);
    g_regexTester.should_match("aaab", "a{1,3}b", icase);
    g_regexTester.should_match("aAAb", "a{1,3}b", icase);
    g_regexTester.should_not_match("ab", "a{2,}b", icase);
    g_regexTester.should_match("aAb", "a{2,}b", icase);
    g_regexTester.should_match("AaAb", "a{2,}b", icase);

    {
        test_regex greedy_a_star(&g_regexTester, "a*", icase);
        greedy_a_star.should_search_match("aAaaAAAaaA", "aAaaAAAaaA");
    }

    {
        test_regex bounded_greedy_a_rep(&g_regexTester, "a{5}", icase);
        bounded_greedy_a_rep.should_search_match("aAaaAAAaaA", "aAaaA");
    }

    {
        test_regex upper_bounded_greedy_a_rep(&g_regexTester, "a{0,5}", icase);
        upper_bounded_greedy_a_rep.should_search_match("aAaaAAAaaA", "aAaaA");
    }

    {
        test_regex lower_bounded_greedy_a_rep(&g_regexTester, "a{4,1000}", icase);
        lower_bounded_greedy_a_rep.should_search_match("aAaaAAAaaA", "aAaaAAAaaA");
    }

    {
        test_regex lower_and_upper_bounded_greedy_a_rep(&g_regexTester, "a{2,5}", icase);
        lower_and_upper_bounded_greedy_a_rep.should_search_match("aAaaAAAaaA", "aAaaA");
    }

    {
        test_regex too_large_min_greedy_a_rep(&g_regexTester, "a{11,1000}", icase);
        too_large_min_greedy_a_rep.should_search_fail("aAaaAAAaaA");
    }
}

void test_gh_6506() {
    // GH-6506: Accelerate greedy multi-character loops
    //
    // Test correct case-insensitive matching.
    for (const string pattern : {"(?:aa)+", "(?:aA)+", "(?:Aa)+", "(?:AA)+"}) {
        g_regexTester.should_not_match("", pattern, icase);
        g_regexTester.should_not_match("a", pattern, icase);
        g_regexTester.should_not_match("A", pattern, icase);
        g_regexTester.should_match("aa", pattern, icase);
        g_regexTester.should_match("aA", pattern, icase);
        g_regexTester.should_match("AA", pattern, icase);
        g_regexTester.should_match("Aa", pattern, icase);
        g_regexTester.should_match("aAaaAAAa", pattern, icase);
        g_regexTester.should_not_match("aAaaAAAaa", pattern, icase);
        g_regexTester.should_not_match("aABa", pattern, icase);
        g_regexTester.should_not_match("aAba", pattern, icase);
        g_regexTester.should_not_match("aAab", pattern, icase);
        g_regexTester.should_not_match("aAaB", pattern, icase);

        {
            test_regex greedy_aa_plus(&g_regexTester, pattern, icase);
            greedy_aa_plus.should_search_match("aaAaaAAAaA", "aaAaaAAAaA");
            greedy_aa_plus.should_search_match("aaAaaAAAa", "aaAaaAAA");
        }
    }

    for (const string pattern : {"(?:ab)+", "(?:aB)+", "(?:Ab)+", "(?:AB)+"}) {
        g_regexTester.should_not_match("", pattern, icase);
        g_regexTester.should_not_match("a", pattern, icase);
        g_regexTester.should_not_match("A", pattern, icase);
        g_regexTester.should_not_match("b", pattern, icase);
        g_regexTester.should_not_match("B", pattern, icase);
        g_regexTester.should_match("ab", pattern, icase);
        g_regexTester.should_match("aB", pattern, icase);
        g_regexTester.should_match("Ab", pattern, icase);
        g_regexTester.should_match("AB", pattern, icase);
        g_regexTester.should_not_match("ba", pattern, icase);
        g_regexTester.should_not_match("bA", pattern, icase);
        g_regexTester.should_not_match("Ba", pattern, icase);
        g_regexTester.should_not_match("BA", pattern, icase);
        g_regexTester.should_match("aBABAbab", pattern, icase);
        g_regexTester.should_not_match("aBABAbaba", pattern, icase);
        g_regexTester.should_not_match("aABa", pattern, icase);
        g_regexTester.should_not_match("aAba", pattern, icase);
        g_regexTester.should_not_match("aAac", pattern, icase);
        g_regexTester.should_not_match("aAaC", pattern, icase);

        {
            test_regex greedy_ab_plus(&g_regexTester, pattern, icase);
            greedy_ab_plus.should_search_match("abAbaBABaB", "abAbaBABaB");
            greedy_ab_plus.should_search_match("abAbaBABa", "abAbaBAB");
            greedy_ab_plus.should_search_match("bAbaBABabA", "AbaBABab");
            greedy_ab_plus.should_search_match("aAbABabAB", "AbABabAB");
            greedy_ab_plus.should_search_match("cbABabAbaBad", "ABabAbaB");
        }
    }
}

void test_gh_6540() {
    // GH-6540: Accelerate greedy loops of small or negated empty character classes
    for (const auto options : {syntax_option_type{}, icase, regex_constants::collate}) {
        for (int i = numeric_limits<char>::min(); i <= numeric_limits<char>::max(); ++i) {
            const auto c = static_cast<char>(i);
            g_regexTester.should_match(string(2u, c), "[^]*", options);
            g_regexTester.should_not_match(string(1u, c), "[]*", options);
        }
    }

    for (const auto options : {syntax_option_type{}, regex_constants::collate}) {
        test_wregex wide_pos_ab_star(&g_regexTester, L"^[ab]*$", options);
        test_wregex wide_neg_ab_star(&g_regexTester, L"^[^ab]*$", options);

        g_regexTester.should_match("abaababb", "[ab]*", options);
        g_regexTester.should_not_match("abaababb", "[^ab]*", options);
        g_regexTester.should_not_match("abaababbcab", "[ab]*", options);
        g_regexTester.should_not_match("abaababbcab", "[^ab]*", options);
        g_regexTester.should_match("aa", "[ab]*", options);
        g_regexTester.should_not_match("aa", "[^ab]*", options);
        g_regexTester.should_match("bb", "[ab]*", options);
        g_regexTester.should_not_match("bb", "[^ab]*", options);
        wide_pos_ab_star.should_search_match(L"aa", L"aa");
        wide_neg_ab_star.should_search_fail(L"aa");
        wide_pos_ab_star.should_search_match(L"bb", L"bb");
        wide_neg_ab_star.should_search_fail(L"bb");

        for (int i = numeric_limits<char>::min(); i <= numeric_limits<char>::max(); ++i) {
            const auto c = static_cast<char>(i);
            if (c != 'a' && c != 'b') {
                g_regexTester.should_not_match(string(1u, c), "[ab]*", options);
                g_regexTester.should_match(string(2u, c), "[^ab]*", options);
                wide_pos_ab_star.should_search_fail(wstring(1u, static_cast<wchar_t>(i)));
                wide_neg_ab_star.should_search_match(
                    wstring(2u, static_cast<wchar_t>(i)), wstring(2u, static_cast<wchar_t>(i)));
            }
        }

        // U+0161 LATIN SMALL LETTER S WITH CARON, U+0162 LATIN CAPITAL LETTER T WITH CEDILLA
        // (code points of a and b + 0x100)
        wide_pos_ab_star.should_search_fail(L"\u0161");
        wide_pos_ab_star.should_search_fail(L"\u0162");
        wide_neg_ab_star.should_search_match(L"\u0161\u0162", L"\u0161\u0162");
    }

    for (string pos_pattern : {"[AB]*", "[Ab]*", "[aB]*", "[ab]*"}) {
        string neg_pattern = "[^" + pos_pattern.substr(1);
        g_regexTester.should_match("abAbaBABaaAaaAAAbaBabABAbbbBbbBBB", pos_pattern, icase);
        g_regexTester.should_not_match("abAbaBABaaAaaAAAbaBabABAbbbBbbBBB", neg_pattern, icase);
        g_regexTester.should_not_match("abAbaBABaaAaaAAAbaBabABAbbbBbbBBBc", pos_pattern, icase);
        g_regexTester.should_not_match("abAbaBABaaAaaAAAbaBabABAbbbBbbBBBc", neg_pattern, icase);
        for (string input : {"aa", "aA", "Aa", "AA", "bb", "bB", "Bb", "BB"}) {
            g_regexTester.should_match(input, pos_pattern, icase);
            g_regexTester.should_not_match(input, neg_pattern, icase);
        }

        for (int i = numeric_limits<char>::min(); i <= numeric_limits<char>::max(); ++i) {
            const auto c = static_cast<char>(i);
            if (c != 'A' && c != 'a' && c != 'B' && c != 'b') {
                g_regexTester.should_not_match(string(1u, c), pos_pattern, icase);
                g_regexTester.should_match(string(2u, c), neg_pattern, icase);
            }
        }
    }

    // U+00FF LATIN SMALL LETTER Y WITH DIAERESIS, U+0178 LATIN CAPITAL LETTER Y WITH DIAERESIS
    for (wstring y_with_diaeresis_pattern_char : {L"\u00ff", L"\u0178"}) {
        test_wregex pos_y_diaeresis_pattern(&g_regexTester, L"^[" + y_with_diaeresis_pattern_char + L"]*$", icase);
        test_wregex neg_y_diaeresis_pattern(&g_regexTester, L"^[^" + y_with_diaeresis_pattern_char + L"]*$", icase);

        pos_y_diaeresis_pattern.should_search_match(L"\u00ff", L"\u00ff");
        neg_y_diaeresis_pattern.should_search_fail(L"\u00ff");
        pos_y_diaeresis_pattern.should_search_match(L"\u0178", L"\u0178");
        neg_y_diaeresis_pattern.should_search_fail(L"\u0178");
    }
}

int main() {
    test_dev10_449367_case_insensitivity_should_work();
    test_dev11_462743_regex_collate_should_not_disable_regex_icase();
    test_dev10_448906_regex_infinite_loops_incorrect_results();
    test_dev10_505773_regex_should_accept_empty_alternations();
    test_dev11_821930_literal_dollar_replacement_characters();
    test_dev10_514062_regex_should_throw_regex_error_rather_than_crash_for_bogus_character_classes();
    test_dev10_767618_nested_quantifiers_should_match();
    test_dev11_291918_more_nested_quantifiers_should_match();
    test_VSO_167760_nested_quantifiers_should_not_infinite_loop();
    test_DDB_153116_replacements();
    test_DDB_169529_replacements();
    test_dev11_900202_regex_should_accept_backreferences();
    test_dev11_900202_regex_should_throw_for_self_referencing_backreferences();
    test_dev10_897466_regex_should_support_more_than_31_capture_groups();
    test_regex_should_throw_for_lookbehind();
    test_regex_simple_loop_detection_enters_alternations_and_assertions();
    test_VSO_159685_trailing_escape_should_throw_error_escape();
    test_dev11_658169_regex_universe_character_classes_should_match_correctly();
    test_VSO_101318_ECMAScript_identity_escapes_should_be_lax();
    test_VSO_208146_regex_should_special_case_optional_as_non_quantifier();
    test_VSO_208146_regex_smoke_test_rewritten_op_question();
    test_VSO_208146_regex_smoke_test_rewritten_explicit_quantifier();
    test_VSO_225160_match_bol_flag();
    test_VSO_225160_match_eol_flag();
    test_VSO_226914_word_boundaries();
    test_construction_from_nullptr_and_zero();
    test_gh_73();
    test_gh_731();
    test_gh_992();
    test_gh_993();
    test_gh_997();
    test_gh_4995();
    test_gh_5058();
    test_gh_5160();
    test_gh_5165();
    test_gh_5167();
    test_gh_5192();
    test_gh_5214();
    test_gh_5243();
    test_gh_5245();
    test_gh_5253();
    test_gh_5362();
    test_gh_5364();
    test_gh_5365();
    test_gh_5371();
    test_gh_5374();
    test_gh_5377();
    test_gh_5490();
    test_gh_5509();
    test_gh_5576();
    test_gh_5672();
    test_gh_5774();
    test_gh_5790();
    test_gh_5792();
    test_gh_5797();
    test_gh_5798();
    test_gh_5865();
    test_gh_5918();
    test_gh_5939();
    test_gh_5944();
    test_gh_6022();
    test_gh_6118();
    test_gh_6147();
    test_gh_6181();
    test_gh_6189();
    test_gh_6191();
    test_gh_6249();
    test_gh_6262();
    test_gh_6267();
    test_gh_6289();
    test_gh_6359();
    test_gh_6423();
    test_gh_6452();
    test_gh_6464();
    test_gh_6475();
    test_gh_6480();
    test_gh_6499();
    test_gh_6506();
    test_gh_6540();

    return g_regexTester.result();
}
