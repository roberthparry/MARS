-- Typed interpolation inputs and independent text/error expectations; assertions and ownership stay in C.
CREATE TABLE IF NOT EXISTS format_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 31 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))
) WITHOUT ROWID;
CREATE INDEX IF NOT EXISTS format_cases_operation ON format_cases(operation,name);

-- Structured text and native scan destinations; executable ownership and ABI-limit checks remain in C.
CREATE TABLE IF NOT EXISTS format_scan_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 31 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('format.scan','tests/format/test_format_scan.c','tests.test_format_scan','format_scan_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO format_scan_cases(name,operation,input,expected) VALUES
    ('named','{unit}:{places}','degrees:6','degrees|6'),
    ('named_reordered','{places}:{unit}','6:degrees','degrees|6'),
    ('automatic','{}:{}','radians:12','radians|12'),
    ('indexed','{1}:{0}','6:degrees','degrees|6'),
    ('leading_zeroes','{unit}:{places}','degrees:0006','degrees|6'),
    ('positive_sign','{unit}:{places}','degrees:+6','degrees|6'),
    ('empty_text','{unit}:{places}',':6','|6'),
    ('whole_final_text','{places}:{unit}','6:degrees:any','degrees:any|6'),
    ('escaped_braces','{{{unit}}}:{places}','{degrees}:6','degrees|6'),
    ('literal_percent','{unit}%:{places}','degrees%:6','degrees|6'),
    ('exact_space','{unit} {places}','degrees 6','degrees|6'),
    ('long_literal','{unit}--{places}','a-b--6','a-b|6'),
    ('unicode','{unit}:{places}','é🙂:6','é🙂|6'),
    ('buffer_exact','{unit}:{places}','abcdefghijklmno:6','abcdefghijklmno|6'),
    ('hex','{unit}:{places:x}','degrees:0x2a','degrees|42'),
    ('hex_upper','{unit}:{places:X}','degrees:2A','degrees|42'),
    ('octal','{unit}:{places:o}','degrees:0o52','degrees|42'),
    ('binary','{unit}:{places:b}','degrees:0b101010','degrees|42'),
    ('negative_unsigned','{unit}:{places}','degrees:-1','error:range'),
    ('negative_zero_unsigned','{unit}:{places}','degrees:-0','error:range'),
    ('overflow','{unit}:{places}','degrees:184467440737095516160','error:range'),
    ('buffer_overflow','{unit}:{places}','abcdefghijklmnop:6','error:range'),
    ('missing_digits','{unit}:{places}','degrees:','error:syntax'),
    ('missing_separator','{unit}:{places}','degrees6','error:syntax'),
    ('trailing_input','{unit}:{places}','degrees:6x','error:syntax'),
    ('trailing_space','{unit}:{places}','degrees:6 ','error:syntax'),
    ('extra_space','{unit} {places}','degrees  6','error:syntax'),
    ('incomplete_prefix','{unit}:{places:x}','degrees:0x','error:syntax'),
    ('invalid_base_digit','{unit}:{places:b}','degrees:102','error:syntax'),
    ('unknown_name','{unit}:{missing}','degrees:6','error:missing'),
    ('unused_destination','{unit}','degrees','error:missing'),
    ('duplicate_destination','{unit}:{places}:{places}','degrees:6:6','error:ambiguous'),
    ('adjacent_fields','{unit}{places}','degrees6','error:syntax'),
    ('unclosed_field','{unit}:{places','degrees:6','error:syntax'),
    ('output_width','{unit}:{places:2d}','degrees:06','error:type'),
    ('output_mask','{unit}:{places:0.00}','degrees:6.00','error:type')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Outward interval certification must check conditions even when both endpoints print identically.
CREATE TABLE IF NOT EXISTS format_interval_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 31 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('format.interval','tests/format/test_format_interval.c','tests.test_format_interval.records',
     'format_interval_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO format_interval_cases(name,operation,input,expected) VALUES
    ('same_side','{probe:[<3.2]0.00;0.00}','31415 1 0 31416 1 0','stable'),
    ('leading_zero','{probe:[<3.2]0.00;0.00}','031415 2 0 31416 1 0','stable'),
    ('threshold_crossing','{probe:[<3.14155]0.00;0.00}','31415 1 0 31416 1 0','crossing'),
    ('equality_between_endpoints','{probe:[=3.14155]0.00;0.00}','31415 1 0 31416 1 0','crossing'),
    ('equality_at_endpoint','{probe:[=3.1415]0.00;0.00}','31415 1 0 31416 1 0','crossing'),
    ('multiple_thresholds','{probe:[<2]0.00;[>4]0.00;0.00}','3 1 0 31 1 0','stable'),
    ('negative_order','{probe:[<-3.14155]0.00;0.00}','31416 1 1 31415 1 1','crossing'),
    ('signed_zero','{probe:0.00;0.00;0.00}','0 1 0 0 1 1','crossing'),
    ('zero_boundary','{probe:0.00;0.00;0.00}','0 1 0 1 -10 0','crossing'),
    ('calendar_conversion','{probe:yyyy-mm-dd}','21 1 0 22 1 0','crossing'),
    ('calendar_exact','{probe:yyyy-mm-dd}','21 1 0 21 1 0','stable'),
    ('fraction_conversion','{probe:0 ?/?}','125 0 0 1251 0 0','stable'),
    ('fraction_choice_crossing','{probe:0/0}','55555555555555555555555555555555555555555555555555555555555555555555555555555554 -1 0 55555555555555555555555555555555555555555555555555555555555555555555555555555556 -1 0','crossing'),
    ('fraction_exact','{probe:0 ?/?}','125 0 0 125 0 0','stable'),
    ('invalid_coefficient','{probe:0.00}','12x 1 0 125 1 0','crossing')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('native_colours_equation_const_roles','render','{"pattern":"{:[Gold][const Amber][var Cyan]expression}","args":[{"type":"equation","value":"{ x + c = 2 | x = 1; c = 3 }"}]}',''||char(27)||'[38;2;255;215;0m{ x + c = 2 | '||char(27)||'[0m'||char(27)||'[36mx = 1'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m; '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc = 3'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m }'||char(27)||'[0m'),
    ('native_colours_equation_function_roles','render','{"pattern":"{:[Gold][const Amber][var Cyan]function}","args":[{"type":"equation","value":"x^2 = 4"}]}',''||char(27)||'[38;2;255;215;0mequation equ('||char(27)||'[0m'||char(27)||'[36mx'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m) {
    return equation(x^2 = 4).
}

`` '||char(27)||'[0m'||char(27)||'[36mx = ?'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m
outputa(solve(equ('||char(27)||'[0m'||char(27)||'[36mx'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m))).'||char(27)||'[0m'),
    ('native_colours_expression_TeX_const_roles','render','{"pattern":"{:[Gold][const Amber][var Cyan]latex}","args":[{"type":"expression","value":"{ x + c | x = ?; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m\left\{ x + c \;\middle|\; '||char(27)||'[0m'||char(27)||'[36mx = ?'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m; '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc = 4'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m \right\}'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;


-- Native presentations borrow compiled prefixes; binding roles follow native semantic metadata.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('native_colours_date_keyword','render','{"pattern":"{:[Amber]date}","args":[{"type":"datetime","value":"2026-06-10T13:05:06"}]}',''||char(27)||'[38;2;255;126;0m2026-06-10'||char(27)||'[0m'),
    ('native_colours_date_iso','render','{"pattern":"{:[Gold]iso}","args":[{"type":"datetime","value":"2026-06-10T13:05:06"}]}',''||char(27)||'[38;2;255;215;0m2026-06-10T13:05:06'||char(27)||'[0m'),
    ('native_colours_date_time','render','{"pattern":"{:[Cyan]time}","args":[{"type":"datetime","value":"2026-06-10T13:05:06"}]}',''||char(27)||'[36m13:05:06'||char(27)||'[0m'),
    ('native_colours_date_french','render','{"pattern":"{:[Amber]fr_FR}","args":[{"type":"datetime","value":"2026-06-10T13:05:06"}]}',''||char(27)||'[38;2;255;126;0m10 juin 2026'||char(27)||'[0m'),
    ('native_colours_date_greek','render','{"pattern":"{:[Gold]el_GR}","args":[{"type":"datetime","value":"2026-06-10T13:05:06"}]}',''||char(27)||'[38;2;255;215;0m10 Ιουνίου 2026'||char(27)||'[0m'),
    ('native_colours_date_alignment','render','{"pattern":"|{:>16:[Amber]date}|","args":[{"type":"datetime","value":"2026-06-10T13:05:06"}]}','|      '||char(27)||'[38;2;255;126;0m2026-06-10'||char(27)||'[0m|'),
    ('native_colours_integer_default','render','{"pattern":"{:[Amber]}","args":[{"type":"int","value":"42"}]}',''||char(27)||'[38;2;255;126;0m42'||char(27)||'[0m'),
    ('native_colours_native_fixed','render','{"pattern":"{:[Gold].2f}","args":[{"type":"double","value":"1.25"}]}',''||char(27)||'[38;2;255;215;0m1.25'||char(27)||'[0m'),
    ('native_colours_text_default','render','{"pattern":"{:[Gold]}","args":[{"type":"text","value":"Ada"}]}',''||char(27)||'[38;2;255;215;0mAda'||char(27)||'[0m'),
    ('native_colours_text_precision','render','{"pattern":"{:[Gold]>6.2s}","args":[{"type":"text","value":"Ada"}]}','    '||char(27)||'[38;2;255;215;0mAd'||char(27)||'[0m'),
    ('native_colours_expression_whole','render','{"pattern":"{:[Gold]expression}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | x = [1, 2, 3]; c = 4 }'||char(27)||'[0m'),
    ('native_colours_expression_default','render','{"pattern":"{:[Gold]}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | x = [1, 2, 3]; c = 4 }'||char(27)||'[0m'),
    ('native_colours_expression_roles','render','{"pattern":"{:[Gold][const Amber][var Cyan]expression}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | '||char(27)||'[0m'||char(27)||'[36mx = [1, 2, 3]'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m; '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc = 4'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m }'||char(27)||'[0m'),
    ('native_colours_expression_roles_default','render','{"pattern":"{:[Gold][const Amber][var Cyan]}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | '||char(27)||'[0m'||char(27)||'[36mx = [1, 2, 3]'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m; '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc = 4'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m }'||char(27)||'[0m'),
    ('native_colours_expression_var_only','render','{"pattern":"{:[Gold][var Cyan]expression}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | '||char(27)||'[0m'||char(27)||'[36mx = [1, 2, 3]'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m; c = 4 }'||char(27)||'[0m'),
    ('native_colours_expression_const_only','render','{"pattern":"{:[Gold][const Amber]expression}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | x = [1, 2, 3]; '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc = 4'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m }'||char(27)||'[0m'),
    ('native_colours_expression_no_base','render','{"pattern":"{:[var Cyan][const Amber]expression}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}','{ x² + c | '||char(27)||'[0m'||char(27)||'[36mx = [1, 2, 3]'||char(27)||'[0m; '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc = 4'||char(27)||'[0m }'),
    ('native_colours_expression_role_case','render','{"pattern":"{:[gold][CONST amber][VaR cyan]expression}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | '||char(27)||'[0m'||char(27)||'[36mx = [1, 2, 3]'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m; '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc = 4'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m }'||char(27)||'[0m'),
    ('native_colours_expression_role_last','render','{"pattern":"{:[Gold][var Red][var Cyan][const Amber]expression}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | '||char(27)||'[0m'||char(27)||'[36mx = [1, 2, 3]'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m; '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc = 4'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m }'||char(27)||'[0m'),
    ('native_colours_expression_no_bindings','render','{"pattern":"{:[Gold][var Cyan][const Amber]expression}","args":[{"type":"expression","value":"3"}]}',''||char(27)||'[38;2;255;215;0m3'||char(27)||'[0m'),
    ('native_colours_expression_unbound','render','{"pattern":"{:[Gold][var Cyan][const Amber]unbound}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0mx² + c'||char(27)||'[0m'),
    ('native_colours_expression_scoped_style','render','{"pattern":"{:[Gold][var Bold Cyan][const Italic Amber]expression}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0m{ x² + c | '||char(27)||'[0m'||char(27)||'[1;36mx = [1, 2, 3]'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m; '||char(27)||'[0m'||char(27)||'[3;38;2;255;126;0mc = 4'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m }'||char(27)||'[0m'),
    ('native_colours_expression_TeX_whole','render','{"pattern":"{:[Gold]latex}","args":[{"type":"expression","value":"x^2 + 1"}]}',''||char(27)||'[38;2;255;215;0m\left\{ x^{2} + 1 \;\middle|\; x = ? \right\}'||char(27)||'[0m'),
    ('native_colours_expression_TeX_roles','render','{"pattern":"{:[Gold][var Cyan]latex}","args":[{"type":"expression","value":"x^2 + 1"}]}',''||char(27)||'[38;2;255;215;0m\left\{ x^{2} + 1 \;\middle|\; '||char(27)||'[0m'||char(27)||'[36mx = ?'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m \right\}'||char(27)||'[0m'),
    ('native_colours_expression_function_roles','render','{"pattern":"{:[Gold][const Amber][var Cyan]function}","args":[{"type":"expression","value":"{ x^2 + c | x = [1, 2, 3]; c = 4 }"}]}',''||char(27)||'[38;2;255;215;0mexpression expr('||char(27)||'[0m'||char(27)||'[36marray x'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m, '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mconst c'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m) {
    return x^2 + c.
}

'||char(27)||'[0m'||char(27)||'[36mx = [1, 2, 3].'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m
'||char(27)||'[0m'||char(27)||'[38;2;255;126;0mconst c = 4.'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m
output(expr('||char(27)||'[0m'||char(27)||'[36mx'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m, '||char(27)||'[0m'||char(27)||'[38;2;255;126;0mc'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m)).'||char(27)||'[0m'),
    ('native_colours_equation_unbound','render','{"pattern":"{:[Amber]unbound}","args":[{"type":"equation","value":"x^2 = 4"}]}',''||char(27)||'[38;2;255;126;0mx² = 4'||char(27)||'[0m'),
    ('native_colours_equation_roles','render','{"pattern":"{:[Gold][const Amber][var Cyan]expression}","args":[{"type":"equation","value":"x^2 = 4"}]}',''||char(27)||'[38;2;255;215;0m{ x² = 4 | '||char(27)||'[0m'||char(27)||'[36mx = ?'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m }'||char(27)||'[0m'),
    ('native_colours_equation_TeX_roles','render','{"pattern":"{:[Gold][var Cyan]latex}","args":[{"type":"equation","value":"x^2 = 4"}]}',''||char(27)||'[38;2;255;215;0m\left\{ x^{2} \;\middle|\; '||char(27)||'[0m'||char(27)||'[36mx = ?'||char(27)||'[0m'||char(27)||'[38;2;255;215;0m \right\} = 4'||char(27)||'[0m'),
    ('native_colours_error_scalar_role','error','{"pattern":"{:[var Cyan]0}","args":[{"type":"int","value":"2"}]}','type'),
    ('native_colours_error_date_role','error','{"pattern":"{:[const Amber]date}","args":[{"type":"datetime","value":"2026-06-10"}]}','type'),
    ('native_colours_error_unknown_role_colour','error','{"pattern":"{:[const NoColour]expression}","args":[{"type":"expression","value":"x"}]}','syntax'),
    ('native_colours_error_role_missing_colour','error','{"pattern":"{:[var Bold]expression}","args":[{"type":"expression","value":"x"}]}','type'),
    ('native_colours_error_role_script','error','{"pattern":"{:[var Subscript Cyan]expression}","args":[{"type":"expression","value":"x"}]}','type'),
    ('native_colours_error_unknown_prefix_colour','error','{"pattern":"{:[NoColour]expression}","args":[{"type":"expression","value":"x"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;


-- MARS signal Amber uses fixed RGB in ordinary, styled, text and date fields.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('named_colour_amber','render','{"pattern":"{:mask:[amber]0}","args":[{"type":"int","value":"2"}]}',''||char(27)||'[38;2;255;126;0m2'||char(27)||'[0m'),
    ('named_colour_upper_amber','render','{"pattern":"{:[AMBER]0}","args":[{"type":"int","value":"2"}]}',''||char(27)||'[38;2;255;126;0m2'||char(27)||'[0m'),
    ('named_colour_mixed_amber','render','{"pattern":"{:[AmBeR]0.00}","args":[{"type":"double","value":"1.25"}]}',''||char(27)||'[38;2;255;126;0m1.25'||char(27)||'[0m'),
    ('named_colour_nonmember_amber','error','{"pattern":"{:[amberx]0}","args":[{"type":"int","value":"2"}]}','syntax'),
    ('named_colour_amber_bold','render','{"pattern":"{:[Bold Amber]0.00}","args":[{"type":"double","value":"1.25"}]}',''||char(27)||'[1;38;2;255;126;0m1.25'||char(27)||'[0m'),
    ('named_colour_amber_italic_text','render','{"pattern":"{:[Italic Amber]@}","args":[{"type":"text","value":"Wait"}]}',''||char(27)||'[3;38;2;255;126;0mWait'||char(27)||'[0m'),
    ('named_colour_amber_underlined','render','{"pattern":"{:[Underlined Amber]0}","args":[{"type":"int","value":"2"}]}',''||char(27)||'[4;38;2;255;126;0m2'||char(27)||'[0m'),
    ('named_colour_amber_script','render','{"pattern":"H{n:[Subscript Amber]0}O x{n:[Superscript Amber]0}","args":[{"name":"n","type":"int","value":"2"}]}','H'||char(27)||'[38;2;255;126;0m₂'||char(27)||'[0mO x'||char(27)||'[38;2;255;126;0m²'||char(27)||'[0m'),
    ('named_colour_amber_date','render','{"pattern":"{:[Amber]yyyy-MM-dd}","args":[{"type":"datetime","value":"2026-06-10"}]}',''||char(27)||'[38;2;255;126;0m2026-06-10'||char(27)||'[0m'),
    ('named_colour_amber_alignment','render','{"pattern":"|{:>8:[Amber]0}|","args":[{"type":"int","value":"2"}]}','|       '||char(27)||'[38;2;255;126;0m2'||char(27)||'[0m|'),
    ('named_colour_amber_sections','render','{"pattern":"{:[Green]+0.0;[Amber](0.0);[Red]\"zero\"}","args":[{"type":"double","value":"-1.25"}]}',''||char(27)||'[38;2;255;126;0m(1.3)'||char(27)||'[0m'),
    ('named_colour_amber_reset','render','{"pattern":"{n:[Amber]0}|{n}","args":[{"name":"n","type":"int","value":"2"}]}',''||char(27)||'[38;2;255;126;0m2'||char(27)||'[0m|2')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;


-- Colours still apply when script conversion leaves the whole field unchanged or empty.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('style_unicode_unmapped_colour','render','{"pattern":"{:[Subscript Gold]@}","args":[{"type":"text","value":"ΑΒ🙂"}]}',char(27)||'[38;2;255;215;0mΑΒ🙂'||char(27)||'[0m'),
    ('style_unicode_empty_colour','render','{"pattern":"{:[Superscript Gold]@}","args":[{"type":"text","value":""}]}',char(27)||'[38;2;255;215;0m'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Portable script glyphs retain other Unicode characters and preserve terminal control payloads exactly.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('style_unicode_superscript_digits','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"0123456789+-=()"}]}','⁰¹²³⁴⁵⁶⁷⁸⁹⁺⁻⁼⁽⁾'),
    ('style_unicode_subscript_digits','render','{"pattern":"{:[Subscript]@}","args":[{"type":"text","value":"0123456789+-=()"}]}','₀₁₂₃₄₅₆₇₈₉₊₋₌₍₎'),
    ('style_unicode_superscript_lowercase','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"abcdefghijklmnopqrstuvwxyz"}]}','ᵃᵇᶜᵈᵉᶠᵍʰⁱʲᵏˡᵐⁿᵒᵖ𐞥ʳˢᵗᵘᵛʷˣʸᶻ'),
    ('style_unicode_subscript_lowercase','render','{"pattern":"{:[Subscript]@}","args":[{"type":"string","value":"abcdefghijklmnopqrstuvwxyz"}]}','ₐbcdₑfgₕᵢⱼₖₗₘₙₒₚqᵣₛₜᵤᵥwₓyz'),
    ('style_unicode_superscript_uppercase','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"ABCDEFGHIJKLMNOPQRSTUVWXYZ"}]}','ᴬᴮꟲᴰᴱꟳᴳᴴᴵᴶᴷᴸᴹᴺᴼᴾꟴᴿ꟱ᵀᵁⱽᵂXYZ'),
    ('style_unicode_subscript_uppercase','render','{"pattern":"{:[Subscript]@}","args":[{"type":"text","value":"ABCDEFGHIJKLMNOPQRSTUVWXYZ"}]}','ABCDEFGHIJKLMNOPQRSTUVWXYZ'),
    ('style_unicode_other_scripts','render','{"pattern":"{:[Subscript]@}","args":[{"type":"text","value":"αβ中文🙂é"}]}','αβ中文🙂é'),
    ('style_unicode_unmapped','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"XYZ.,!?🙂é"}]}','XYZ.,!?🙂é'),
    ('style_unicode_combining','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"é 2"}]}','ᵉ́ ²'),
    ('style_unicode_empty','render','{"pattern":"{:[Subscript]@}","args":[{"type":"text","value":""}]}',''),
    ('style_unicode_sgr','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"\u001b[31m12\u001b[0m"}]}',''||char(27)||'[31m¹²'||char(27)||'[0m'),
    ('style_unicode_colon_sgr','render','{"pattern":"{:[Subscript]@}","args":[{"type":"text","value":"\u001b[38:2::255:215:0m12\u001b[0m"}]}',''||char(27)||'[38:2::255:215:0m₁₂'||char(27)||'[0m'),
    ('style_unicode_hyperlink','render','{"pattern":"{:[Subscript]@}","args":[{"type":"text","value":"\u001b]8;;https://example.test/a12\u001b\\12\u001b]8;;\u001b\\"}]}',''||char(27)||']8;;https://example.test/a12'||char(27)||'\₁₂'||char(27)||']8;;'||char(27)||'\'),
    ('style_unicode_hyperlink_bell','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"\u001b]8;;https://example.test/a12\u000712\u001b]8;;\u0007"}]}',char(27)||']8;;https://example.test/a12'||char(7)||'¹²'||char(27)||']8;;'||char(7)),
    ('style_unicode_unterminated_control','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"\u001b]8;;https://example.test/a12"}]}',''||char(27)||']8;;https://example.test/a12'),
    ('style_unicode_already_scripted','render','{"pattern":"{:[Superscript]@}","args":[{"type":"text","value":"²₃⁺₋"}]}','²₃⁺₋'),
    ('style_unicode_alignment','render','{"pattern":"|{:>6:[Subscript Gold]0}|","args":[{"type":"int","value":"12"}]}','|    '||char(27)||'[38;2;255;215;0m₁₂'||char(27)||'[0m|'),
    ('style_unicode_negative','render','{"pattern":"{:[Subscript Gold]0.00}","args":[{"type":"double","value":"-12.5"}]}',''||char(27)||'[38;2;255;215;0m₋₁₂.₅₀'||char(27)||'[0m'),
    ('style_unicode_date','render','{"pattern":"{:[Superscript]yyyy-MM-dd}","args":[{"type":"datetime","value":"2026-06-10"}]}','²⁰²⁶⁻⁰⁶⁻¹⁰')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;


-- Text effects and foregrounds compile into one deterministic prefix, with a reset per selected field.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('style_bold_colour','render','{"pattern":"{x:[Bold Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',''||char(27)||'[1;33m12.50'||char(27)||'[0m'),
    ('style_bold_alone','render','{"pattern":"{:[Bold]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1m12.50'||char(27)||'[0m'),
    ('style_dim_colour','render','{"pattern":"{x:[Dim Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',''||char(27)||'[2;33m12.50'||char(27)||'[0m'),
    ('style_dim_alone','render','{"pattern":"{:[Dim]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[2m12.50'||char(27)||'[0m'),
    ('style_italic_colour','render','{"pattern":"{x:[Italic Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',''||char(27)||'[3;33m12.50'||char(27)||'[0m'),
    ('style_italic_alone','render','{"pattern":"{:[Italic]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[3m12.50'||char(27)||'[0m'),
    ('style_underline_colour','render','{"pattern":"{x:[Underline Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',''||char(27)||'[4;33m12.50'||char(27)||'[0m'),
    ('style_underline_alone','render','{"pattern":"{:[Underline]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[4m12.50'||char(27)||'[0m'),
    ('style_underlined_colour','render','{"pattern":"{x:[Underlined Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',''||char(27)||'[4;33m12.50'||char(27)||'[0m'),
    ('style_underlined_alone','render','{"pattern":"{:[Underlined]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[4m12.50'||char(27)||'[0m'),
    ('style_strike_colour','render','{"pattern":"{x:[Strike Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',''||char(27)||'[9;33m12.50'||char(27)||'[0m'),
    ('style_strike_alone','render','{"pattern":"{:[Strike]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[9m12.50'||char(27)||'[0m'),
    ('style_striked_colour','render','{"pattern":"{x:[Strikethrough Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',''||char(27)||'[9;33m12.50'||char(27)||'[0m'),
    ('style_striked_alone','render','{"pattern":"{:[Strikethrough]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[9m12.50'||char(27)||'[0m'),
    ('style_strikethrough_colour','render','{"pattern":"{x:[Strikethrough Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',''||char(27)||'[9;33m12.50'||char(27)||'[0m'),
    ('style_strikethrough_alone','render','{"pattern":"{:[Strikethrough]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[9m12.50'||char(27)||'[0m'),
    ('style_superscript_colour','render','{"pattern":"{x:[Superscript Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',char(27)||'[33m¹².⁵⁰'||char(27)||'[0m'),
    ('style_superscript_alone','render','{"pattern":"{:[Superscript]0.00}","args":[{"type":"double","value":"12.5"}]}','¹².⁵⁰'),
    ('style_subscript_colour','render','{"pattern":"{x:[Subscript Yellow]0.00}","args":[{"name":"x","type":"double","value":"12.5"}]}',char(27)||'[33m₁₂.₅₀'||char(27)||'[0m'),
    ('style_subscript_alone','render','{"pattern":"{:[Subscript]0.00}","args":[{"type":"double","value":"12.5"}]}','₁₂.₅₀'),
    ('style_combined','render','{"pattern":"{:[Bold Italic Underlined Gold]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1;3;4;38;2;255;215;0m12.50'||char(27)||'[0m'),
    ('style_all_effects','render','{"pattern":"{:[Dim Strikethrough Underlined Italic Bold Superscript White]0.00}","args":[{"type":"double","value":"12.5"}]}',char(27)||'[1;2;3;4;9;37m¹².⁵⁰'||char(27)||'[0m'),
    ('style_all_effects_rgb','render','{"pattern":"{:[Dim Strikethrough Underlined Italic Bold Subscript LightGrey]0.00}","args":[{"type":"double","value":"12.5"}]}',char(27)||'[1;2;3;4;9;38;2;211;211;211m₁₂.₅₀'||char(27)||'[0m'),
    ('style_spacing_case','render','{"pattern":"{:[  bOlD   iTaLiC   gOlD  ]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1;3;38;2;255;215;0m12.50'||char(27)||'[0m'),
    ('style_palette','render','{"pattern":"{:[Bold Color 40]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1;38;2;255;204;153m12.50'||char(27)||'[0m'),
    ('style_duplicates','render','{"pattern":"{:[Bold Bold Underlined Underline Strikethrough Strike Strikethrough Gold]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1;4;9;38;2;255;215;0m12.50'||char(27)||'[0m'),
    ('style_separate_brackets','render','{"pattern":"{:[Yellow][Bold][Italic Gold]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1;3;38;2;255;215;0m12.50'||char(27)||'[0m'),
    ('style_last_colour','render','{"pattern":"{:[Bold Gold][Peach]0.00}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1;38;2;255;204;153m12.50'||char(27)||'[0m'),
    ('style_last_subscript','render','{"pattern":"{:[Superscript Subscript Gold]0.00}","args":[{"type":"double","value":"12.5"}]}',char(27)||'[38;2;255;215;0m₁₂.₅₀'||char(27)||'[0m'),
    ('style_last_superscript','render','{"pattern":"{:[Subscript][Bold Superscript Gold]0.00}","args":[{"type":"double","value":"12.5"}]}',char(27)||'[1;38;2;255;215;0m¹².⁵⁰'||char(27)||'[0m'),
    ('style_field_reset','render','{"pattern":"{v:[Bold Yellow]0.00}|{v:0.00}|{v:[Italic Gold]0.00}","args":[{"name":"v","type":"double","value":"12.5"}]}',''||char(27)||'[1;33m12.50'||char(27)||'[0m|12.50|'||char(27)||'[3;38;2;255;215;0m12.50'||char(27)||'[0m'),
    ('style_text','render','{"pattern":"{:[Italic Yellow]@}","args":[{"type":"text","value":"Hello 🙂"}]}',''||char(27)||'[3;33mHello 🙂'||char(27)||'[0m'),
    ('style_owned_text','render','{"pattern":"{:[Underlined Gold]@}","args":[{"type":"string","value":"Hello"}]}',''||char(27)||'[4;38;2;255;215;0mHello'||char(27)||'[0m'),
    ('style_date','render','{"pattern":"{:[Bold Gold]dddd, d MMMM yyyy}","args":[{"type":"datetime","value":"2026-06-10"}]}',''||char(27)||'[1;38;2;255;215;0mWednesday, 10 June 2026'||char(27)||'[0m'),
    ('style_date_case','render','{"pattern":"{:[Italic Gold][upper]ddd}","args":[{"type":"datetime","value":"2026-06-10"}]}',''||char(27)||'[3;38;2;255;215;0mWED'||char(27)||'[0m'),
    ('style_contextual_date','render','{"pattern":"{:mask:[Underlined Gold]ddd, d mmmm yyyy}","args":[{"type":"datetime","value":"2026-06-10"}]}',''||char(27)||'[4;38;2;255;215;0mWed, 10 June 2026'||char(27)||'[0m'),
    ('style_number','render','{"pattern":"{:[Strikethrough Gold]0.00}","args":[{"type":"number","value":"5/4"}]}',''||char(27)||'[9;38;2;255;215;0m1.25'||char(27)||'[0m'),
    ('style_qfloat','render','{"pattern":"{:[Bold Yellow]0.00}","args":[{"type":"qfloat","value":"1.25"}]}',''||char(27)||'[1;33m1.25'||char(27)||'[0m'),
    ('style_qcomplex','render','{"pattern":"{:[Italic Gold]0.00}","args":[{"type":"complex","value":"1.25"}]}',''||char(27)||'[3;38;2;255;215;0m1.25'||char(27)||'[0m'),
    ('style_aligned','render','{"pattern":"|{:>9:[Underlined Gold]0.00}|","args":[{"type":"double","value":"12.5"}]}','|    '||char(27)||'[4;38;2;255;215;0m12.50'||char(27)||'[0m|'),
    ('style_fraction','render','{"pattern":"{:[Bold Gold]# ?/?}","args":[{"type":"number","value":"5/4"}]}',''||char(27)||'[1;38;2;255;215;0m1 1/4'||char(27)||'[0m'),
    ('style_scientific','render','{"pattern":"{:[Italic Yellow]0.00E+00}","args":[{"type":"int","value":"1250"}]}',''||char(27)||'[3;33m1.25E+03'||char(27)||'[0m'),
    ('style_counted','render','{"pattern":"{:[Bold Gold]0.0(4)}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1;38;2;255;215;0m12.5000'||char(27)||'[0m'),
    ('style_positive','render','{"pattern":"{:[Bold Green]+0.0;[Italic Red](0.0);[Strikethrough Gold]\"zero\";[Underlined Cyan]@}","args":[{"type":"double","value":"12.5"}]}',''||char(27)||'[1;32m+12.5'||char(27)||'[0m'),
    ('style_negative','render','{"pattern":"{:[Bold Green]+0.0;[Italic Red](0.0);[Strikethrough Gold]\"zero\";[Underlined Cyan]@}","args":[{"type":"double","value":"-12.5"}]}',''||char(27)||'[3;31m(12.5)'||char(27)||'[0m'),
    ('style_zero','render','{"pattern":"{:[Bold Green]+0.0;[Italic Red](0.0);[Strikethrough Gold]\"zero\";[Underlined Cyan]@}","args":[{"type":"double","value":"0"}]}',''||char(27)||'[9;38;2;255;215;0mzero'||char(27)||'[0m'),
    ('style_negative_zero','render','{"pattern":"{:[Bold Green]+0.0;[Italic Red](0.0);[Strikethrough Gold]\"zero\";[Underlined Cyan]@}","args":[{"type":"double","value":"-0"}]}',''||char(27)||'[9;38;2;255;215;0mzero'||char(27)||'[0m'),
    ('style_text_section','render','{"pattern":"{:[Bold Green]+0.0;[Italic Red](0.0);[Strikethrough Gold]\"zero\";[Underlined Cyan]@}","args":[{"type":"text","value":"hello"}]}',''||char(27)||'[4;36mhello'||char(27)||'[0m'),
    ('style_error_unknown_style','error','{"pattern":"{:[Boldd Yellow]0.00}","args":[{"type":"double","value":"12.5"}]}','syntax'),
    ('style_error_unknown_colour','error','{"pattern":"{:[Bold Yellowish]0.00}","args":[{"type":"double","value":"12.5"}]}','syntax'),
    ('style_error_missing_space','error','{"pattern":"{:[BoldYellow]0.00}","args":[{"type":"double","value":"12.5"}]}','syntax'),
    ('style_error_colour_first','error','{"pattern":"{:[Gold Bold]0.00}","args":[{"type":"double","value":"12.5"}]}','syntax'),
    ('style_error_unknown_after_style','error','{"pattern":"{:[Bold False Gold]0.00}","args":[{"type":"double","value":"12.5"}]}','syntax'),
    ('style_error_blank','error','{"pattern":"{:[   ]0.00}","args":[{"type":"double","value":"12.5"}]}','syntax'),
    ('style_error_palette_range','error','{"pattern":"{:[Bold Color57]0.00}","args":[{"type":"double","value":"12.5"}]}','syntax'),
    ('style_error_unknown_second_bracket','error','{"pattern":"{:[Bold Gold][NoStyle]0.00}","args":[{"type":"double","value":"12.5"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;


-- The dollar suffix selects textual weekday fields; all seven names share the same compiled width rule.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('weekday_text_monday','render','{"pattern":"{dt:d$}|{dt:dd$}|{dt:ddd$}|{dt:dddd$}","args":[{"name":"dt","type":"datetime","value":"2026-06-08"}]}','M|Mo|Mon|Monday'),
    ('weekday_text_tuesday','render','{"pattern":"{dt:d$}|{dt:dd$}|{dt:ddd$}|{dt:dddd$}","args":[{"name":"dt","type":"datetime","value":"2026-06-09"}]}','T|Tu|Tue|Tuesday'),
    ('weekday_text_wednesday','render','{"pattern":"{dt:d$}|{dt:dd$}|{dt:ddd$}|{dt:dddd$}","args":[{"name":"dt","type":"datetime","value":"2026-06-10"}]}','W|We|Wed|Wednesday'),
    ('weekday_text_thursday','render','{"pattern":"{dt:d$}|{dt:dd$}|{dt:ddd$}|{dt:dddd$}","args":[{"name":"dt","type":"datetime","value":"2026-06-11"}]}','T|Th|Thu|Thursday'),
    ('weekday_text_friday','render','{"pattern":"{dt:d$}|{dt:dd$}|{dt:ddd$}|{dt:dddd$}","args":[{"name":"dt","type":"datetime","value":"2026-06-12"}]}','F|Fr|Fri|Friday'),
    ('weekday_text_saturday','render','{"pattern":"{dt:d$}|{dt:dd$}|{dt:ddd$}|{dt:dddd$}","args":[{"name":"dt","type":"datetime","value":"2026-06-13"}]}','S|Sa|Sat|Saturday'),
    ('weekday_text_sunday','render','{"pattern":"{dt:d$}|{dt:dd$}|{dt:ddd$}|{dt:dddd$}","args":[{"name":"dt","type":"datetime","value":"2026-06-14"}]}','S|Su|Sun|Sunday'),
    ('weekday_text_existing_codes','render','{"pattern":"{dt:d}|{dt:dd}|{dt:ddd}|{dt:dddd}","args":[{"name":"dt","type":"datetime","value":"2026-06-10"}]}','10|10|Wed|Wednesday'),
    ('weekday_text_case','render','{"pattern":"{dt:[upper]dd$ [lower]dd$ [title]dd$}","args":[{"name":"dt","type":"datetime","value":"2026-06-10"}]}','WE we We'),
    ('weekday_text_mixed_mask','render','{"pattern":"{:yyyy-MM-dd (dd$)}","args":[{"type":"datetime","value":"2026-06-10"}]}','2026-06-10 (We)'),
    ('weekday_text_contextual_mode','render','{"pattern":"{:mask:dd$, dd mmmm yyyy}","args":[{"type":"datetime","value":"2026-06-10"}]}','We, 10 June 2026'),
    ('weekday_text_alignment','render','{"pattern":"|{:>5:dd$}|","args":[{"type":"datetime","value":"2026-06-10"}]}','|   We|'),
    ('weekday_text_quoted_dollar','render','{"pattern":"{:dd\"$\"}","args":[{"type":"datetime","value":"2026-06-10"}]}','10$'),
    ('weekday_text_escaped_dollar','render','{"pattern":"{:dd\\$}","args":[{"type":"datetime","value":"2026-06-10"}]}','10$'),
    ('weekday_text_serial','render','{"pattern":"{value:mask:d$}|{value:mask:dd$}|{value:mask:ddd$}|{value:mask:dddd$}","args":[{"name":"value","type":"int","value":"1"}]}','S|Su|Sun|Sunday'),
    ('weekday_text_colour','render','{"pattern":"{:[Gold]dd$}","args":[{"type":"datetime","value":"2026-06-10"}]}',char(27)||'[38;2;255;215;0mWe'||char(27)||'[0m'),
    ('weekday_text_error_too_long','error','{"pattern":"{:ddddd$}","args":[{"type":"datetime","value":"2026-06-10"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Compact runs retain independent expected decimal text, with live named counts and global significant precision.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('run_maximum_places','render','{"pattern":"{:0.0(10000)}","args":[{"type":"int","value":"0"}]}','0.'||replace(hex(zeroblob(10000)),'00','0')),
    ('run_wide_exponent','render','{"pattern":"{:0.0E+0(64)}","args":[{"type":"double","value":"1"}]}','1.0E+'||replace(hex(zeroblob(64)),'00','0')),
    ('run_fixed_minimum','render','{"pattern":"{:0.0(2)#(3)}","args":[{"type":"double","value":"1.25"}]}','1.25'),
    ('run_fixed_padding','render','{"pattern":"{:0.0(4)#(3)}","args":[{"type":"double","value":"1.25"}]}','1.2500'),
    ('run_fixed_rounding','render','{"pattern":"{:0.0(2)#(3)}","args":[{"type":"number","value":"123456789/100000000"}]}','1.23457'),
    ('run_total_not_extra','render','{"pattern":"{:0.0(3)}","args":[{"type":"int","value":"2"}]}','2.000'),
    ('run_integer_padding','render','{"pattern":"{:0(8).00}","args":[{"type":"int","value":"1234"}]}','00001234.00'),
    ('run_zero_optional','render','{"pattern":"{:0.00#(0)}","args":[{"type":"double","value":"1.25"}]}','1.25'),
    ('run_reserved_places','render','{"pattern":"{:0.0?(3)}","args":[{"type":"double","value":"1.25"}]}','1.25  '),
    ('run_named','render','{"pattern":"{value:0.00#(x)}","args":[{"name":"value","type":"number","value":"1/7"},{"name":"x","type":"int","value":"3"}]}','0.14286'),
    ('run_named_reordered','render','{"pattern":"{value:0.00#(x)}","args":[{"name":"x","type":"uint","value":"1"},{"name":"value","type":"number","value":"1/7"}]}','0.143'),
    ('run_named_zero','render','{"pattern":"{value:0.00#(x)}","args":[{"name":"x","type":"int","value":"0"},{"name":"value","type":"number","value":"1/7"}]}','0.14'),
    ('run_named_integer','render','{"pattern":"{value:0(x).00}","args":[{"name":"x","type":"int","value":"6"},{"name":"value","type":"int","value":"42"}]}','000042.00'),
    ('run_scientific','render','{"pattern":"{:0.0(3)E+0(4)}","args":[{"type":"double","value":"1234.5"}]}','1.235E+0003'),
    ('run_scientific_named','render','{"pattern":"{value:0.00E+0(x)}","args":[{"name":"x","type":"int","value":"5"},{"name":"value","type":"double","value":"1250"}]}','1.25E+00003'),
    ('run_space_grouping','render','{"pattern":"{:# ##0.00}","args":[{"type":"number","value":"123456789/100"}]}','1 234 567.89'),
    ('run_comma_grouping','render','{"pattern":"{:#,##0.00}","args":[{"type":"number","value":"123456789/100"}]}','1,234,567.89'),
    ('run_space_scaling','render','{"pattern":"{:# ##0,.00}","args":[{"type":"number","value":"123456789/100"}]}','1 234.57'),
    ('run_quoted_space','render','{"pattern":"{:#\" \"##0.00}","args":[{"type":"number","value":"123456789/100"}]}','1234 567.89'),
    ('run_escaped_space','render','{"pattern":"{:#\\ ##0.00}","args":[{"type":"number","value":"123456789/100"}]}','1234 567.89'),
    ('run_fraction_space_unchanged','render','{"pattern":"{:# ?/?}","args":[{"type":"number","value":"5/4"}]}','1 1/4'),
    ('run_global_fraction','render','{"global_digits":"6","pattern":"{:0.0#(*)}","args":[{"type":"number","value":"1/7"}]}','0.142857'),
    ('run_global_integer_budget','render','{"global_digits":"6","pattern":"{:#,##0.0#(*)}","args":[{"type":"number","value":"123456789/10000"}]}','12,345.7'),
    ('run_global_small','render','{"global_digits":"6","pattern":"{:0.00#(*)}","args":[{"type":"number","value":"1/300000000"}]}','0.00000000333333'),
    ('run_global_mpfr','render','{"global_digits":"12","pattern":"{:0.00#(*)}","args":[{"type":"number","value":"1.23456789012345678901234567890123456789","digits":"80"}]}','1.23456789012'),
    ('run_global_scientific','render','{"global_digits":"6","pattern":"{:0.0#(*)E+00}","args":[{"type":"number","value":"123456789/10000"}]}','1.23457E+04'),
    ('run_global_engineering','render','{"global_digits":"6","pattern":"{:##0.0#(*)E+00}","args":[{"type":"number","value":"123456789/10000"}]}','12.3457E+03'),
    ('run_global_carry','render','{"global_digits":"3","pattern":"{:0.0#(*)}","args":[{"type":"number","value":"9999/1000"}]}','10.0'),
    ('run_global_caps_optional_prefix','render','{"global_digits":"6","pattern":"{:0.00#(49)#(*)}","args":[{"type":"number","value":"1/7"}]}','0.142857'),
    ('run_global_keeps_required_prefix','render','{"global_digits":"3","pattern":"{:0.#(4)0#(*)}","args":[{"type":"double","value":"1.25"}]}','1.25000'),
    ('run_global_minimum','render','{"global_digits":"2","pattern":"{:0.0(4)#(*)}","args":[{"type":"double","value":"1.25"}]}','1.2500'),
    ('run_global_percent','render','{"global_digits":"4","pattern":"{:0.0#(*)%}","args":[{"type":"number","value":"1234567/10000000"}]}','12.35%'),
    ('run_global_float','render','{"global_digits":"8","pattern":"{:0.00#(*)}","args":[{"type":"float","value":"1.25"}]}','1.25'),
    ('run_global_double','render','{"global_digits":"8","pattern":"{:0.00#(*)}","args":[{"type":"double","value":"1.25"}]}','1.25'),
    ('run_global_long_double','render','{"global_digits":"8","pattern":"{:0.00#(*)}","args":[{"type":"longdouble","value":"1.25"}]}','1.25'),
    ('run_global_qfloat','render','{"global_digits":"8","pattern":"{:0.00#(*)}","args":[{"type":"qfloat","value":"1.25"}]}','1.25'),
    ('run_global_real_complex','render','{"global_digits":"8","pattern":"{:0.00#(*)}","args":[{"type":"complex","value":"1.25"}]}','1.25'),
    ('run_global_signed_zero','render','{"global_digits":"8","pattern":"{:0.00#(*)}","args":[{"type":"double","value":"-0"}]}','-0.00'),
    ('run_space_negative','render','{"pattern":"{:# ##0.0(2)}","args":[{"type":"int","value":"-1234567"}]}','-1 234 567.00'),
    ('run_fixed_128','render','{"pattern":"{:# ##0.0(128)#(32)}","args":[{"type":"double","value":"1.25"}]}','1.25'||replace(hex(zeroblob(126)),'00','0')),
    ('run_global_subnormal','render','{"global_digits":"6","pattern":"{:0.#(*)}","args":[{"type":"double","value":"0x0.0000000000001p-1022"}]}','0.'||replace(hex(zeroblob(323)),'00','0')||'494066'),
    ('run_error_missing','error','{"pattern":"{:0.00#(x)}","args":[{"type":"double","value":"1.25"}]}','missing'),
    ('run_error_ambiguous','error','{"pattern":"{:0.00#(x)}","args":[{"type":"double","value":"1.25"},{"name":"x","type":"int","value":"2"},{"name":"x","type":"int","value":"3"}]}','ambiguous'),
    ('run_error_type','error','{"pattern":"{:0.00#(x)}","args":[{"type":"double","value":"1.25"},{"name":"x","type":"double","value":"2"}]}','type'),
    ('run_error_negative','error','{"pattern":"{:0.00#(x)}","args":[{"type":"double","value":"1.25"},{"name":"x","type":"int","value":"-1"}]}','range'),
    ('run_error_unsigned_range','error','{"pattern":"{:0.00#(x)}","args":[{"type":"double","value":"1.25"},{"name":"x","type":"uint","value":"18446744073709551615"}]}','range'),
    ('run_error_total_range','error','{"pattern":"{:0.00#(x)}","args":[{"type":"double","value":"1.25"},{"name":"x","type":"int","value":"10000"}]}','range'),
    ('run_error_literal_range','error','{"pattern":"{:0.0(10001)}","args":[{"type":"double","value":"1.25"}]}','range'),
    ('run_error_literal_overflow','error','{"pattern":"{:0.0(99999999999999999999999999999999)}","args":[{"type":"double","value":"1.25"}]}','range'),
    ('run_error_empty','error','{"pattern":"{:0.0()}","args":[{"type":"double","value":"1.25"}]}','syntax'),
    ('run_error_unclosed','error','{"pattern":"{:0.0(x}","args":[{"type":"double","value":"1.25"}]}','syntax'),
    ('run_error_expression','error','{"pattern":"{:0.0(x+1)}","args":[{"type":"double","value":"1.25"}]}','syntax'),
    ('run_error_required_global','error','{"pattern":"{:0.0(*)}","args":[{"type":"double","value":"1.25"}]}','syntax'),
    ('run_error_integer_global','error','{"pattern":"{:#(*).00}","args":[{"type":"double","value":"1.25"}]}','syntax'),
    ('run_error_global_middle','error','{"pattern":"{:0.#(*)0}","args":[{"type":"double","value":"1.25"}]}','syntax'),
    ('run_error_global_exponent','error','{"pattern":"{:0.0E+#(*)}","args":[{"type":"double","value":"1.25"}]}','syntax'),
    ('run_error_fraction','error','{"pattern":"{:#(3)/#}","args":[{"type":"double","value":"1.25"}]}','syntax'),
    ('run_error_date','error','{"pattern":"{:yyyy-MM-dd hh:mm:ss.0(3)}","args":[{"type":"datetime","value":"2026-06-10"}]}','syntax'),
    ('run_error_global_range','error','{"global_digits":"10001","pattern":"{:0.0#(*)}","args":[{"type":"double","value":"1.25"}]}','range'),
    ('run_error_mixed_grouping','error','{"pattern":"{:#,##0 ##0.00}","args":[{"type":"double","value":"1.25"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Each section has an independent colour; the explicit zero section also selects IEEE negative zero.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_colour_all_sections','render','{"pattern":"{positive:[Green]+0.00;[Red](0.00);[Blue]\"zero\"}\n{negative:[Green]+0.00;[Red](0.00);[Blue]\"zero\"}\n{zero:[Green]+0.00;[Red](0.00);[Blue]\"zero\"}\n{negative_zero:[Green]+0.00;[Red](0.00);[Blue]\"zero\"}","args":[{"name":"positive","type":"double","value":"1.25"},{"name":"negative","type":"double","value":"-2.5"},{"name":"zero","type":"double","value":"0.0"},{"name":"negative_zero","type":"double","value":"-0.0"}]}',char(27)||'[32m+1.25'||char(27)||'[0m'||char(10)||char(27)||'[31m(2.50)'||char(27)||'[0m'||char(10)||char(27)||'[34mzero'||char(27)||'[0m'||char(10)||char(27)||'[34mzero'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('format.render','tests/format/test_format.c','tests.test_format_render','format_cases','render'),
    ('format.errors','tests/format/test_format.c','tests.test_format_errors','format_cases','error'),
    ('format.stream','tests/format/test_format.c','tests.test_format_streams','format_cases','render'),
    ('format.stream_errors','tests/format/test_format.c','tests.test_format_stream_errors','format_cases','error')
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('literal_empty','render','{"pattern":"","args":[]}',''),
    ('literal_percent_braces','render','{"pattern":"100% {{ready}}","args":[]}','100% {ready}'),
    ('inserted_text_is_data','render','{"pattern":"{}","args":[{"type":"text","value":"{missing}: 100%"}]}','{missing}: 100%'),
    ('utf8_binding_name','render','{"pattern":"{κόσμος}","args":[{"type":"int","name":"κόσμος","value":"7"}]}','7'),
    ('named_native_fixed','render','{"pattern":"{name}: x={x:.3f}","args":[{"type":"text","name":"name","value":"Ada"},{"type":"qfloat","name":"x","value":"1.25"}]}','Ada: x=1.250'),
    ('automatic_positions','render','{"pattern":"{} + {}","args":[{"type":"int","value":"4"},{"type":"int","value":"7"}]}','4 + 7'),
    ('indexed_repeat','render','{"pattern":"{1}/{0}/{1}","args":[{"type":"int","value":"4"},{"type":"int","value":"7"}]}','7/4/7'),
    ('named_with_automatic','render','{"pattern":"{name}: {}","args":[{"type":"int","value":"42"},{"type":"text","name":"name","value":"Ada"}]}','Ada: 42'),
    ('named_with_indexed','render','{"pattern":"{name}: {0}","args":[{"type":"int","value":"42"},{"type":"text","name":"name","value":"Ada"}]}','Ada: 42'),
    ('duplicate_names_positional','render','{"pattern":"{} {}","args":[{"type":"int","name":"x","value":"1"},{"type":"int","name":"x","value":"2"}]}','1 2'),
    ('signed_minimum','render','{"pattern":"{}","args":[{"type":"int","value":"-9223372036854775808"}]}','-9223372036854775808'),
    ('unsigned_maximum','render','{"pattern":"{}","args":[{"type":"uint","value":"18446744073709551615"}]}','18446744073709551615'),
    ('signed_padding','render','{"pattern":"{:+06d}","args":[{"type":"int","value":"42"}]}','+00042'),
    ('negative_padding','render','{"pattern":"{:06d}","args":[{"type":"int","value":"-42"}]}','-00042'),
    ('hex_prefix_padding','render','{"pattern":"{:+#010x}","args":[{"type":"uint","value":"255"}]}','+0x00000ff'),
    ('upper_hex','render','{"pattern":"{:#X}","args":[{"type":"int","value":"255"}]}','0XFF'),
    ('binary_prefix','render','{"pattern":"{:#b}","args":[{"type":"int","value":"5"}]}','0b101'),
    ('octal_prefix','render','{"pattern":"{:#o}","args":[{"type":"int","value":"15"}]}','0o17'),
    ('unicode_scalar','render','{"pattern":"{:c}","args":[{"type":"int","value":"937"}]}','Ω'),
    ('bool_default','render','{"pattern":"{} {}","args":[{"type":"bool","value":true},{"type":"bool","value":false}]}','true false'),
    ('bool_numeric','render','{"pattern":"{:04d}","args":[{"type":"bool","value":true}]}','0001'),
    ('float_fixed','render','{"pattern":"{:.3f}","args":[{"type":"float","value":"1.25"}]}','1.250'),
    ('double_scientific','render','{"pattern":"{:.2e}","args":[{"type":"double","value":"1.25"}]}','1.25e+00'),
    ('double_general','render','{"pattern":"{:.3g}","args":[{"type":"double","value":"1.25"}]}','1.25'),
    ('long_double_fixed','render','{"pattern":"{:.4f}","args":[{"type":"longdouble","value":"1.25"}]}','1.2500'),
    ('double_zero_signed','render','{"pattern":"{:+.2f}","args":[{"type":"double","value":"-0"}]}','-0.00'),
    ('float_alternate','render','{"pattern":"{:#.0f}","args":[{"type":"double","value":"2"}]}','2.'),
    ('float_nonfinite','render','{"pattern":"{:+F}","args":[{"type":"double","value":"inf"}]}','+INF'),
    ('null_cstring','render','{"pattern":"{}","args":[{"type":"text","value":null}]}','(null)'),
    ('null_string','render','{"pattern":"{}","args":[{"type":"string","value":null}]}','(null)'),
    ('null_pointer','render','{"pattern":"{}","args":[{"type":"pointer"}]}','0x0'),
    ('center_fill','render','{"pattern":"{:*^7s}","args":[{"type":"text","value":"abc"}]}','**abc**'),
    ('odd_center_fill','render','{"pattern":"{:_^6s}","args":[{"type":"text","value":"abc"}]}','_abc__'),
    ('unicode_precision','render','{"pattern":"{:>4.1s}","args":[{"type":"string","value":"é🙂"}]}','   é'),
    ('view_unicode','render','{"pattern":"{:.1s}","args":[{"type":"view","value":"Ω🙂"}]}','Ω'),
    ('rune_combining','render','{"pattern":"{}","args":[{"type":"rune","value":"éx"}]}','é'),
    ('string_precision_zero','render','{"pattern":"[{:.0s}]","args":[{"type":"text","value":"text"}]}','[]'),
    ('native_complex_fixed','render','{"pattern":"{:.2f}","args":[{"type":"complex","value":"(1.25,-2.5)"}]}','1.25 - 2.50i'),
    ('native_complex_unit','render','{"pattern":"{}","args":[{"type":"complex","value":"-i"}]}','-i'),
    ('native_qfloat_infinity','render','{"pattern":"{:+F}","args":[{"type":"qfloat","hi":"inf","lo":"0"}]}','+INF'),
    ('native_qfloat_low_infinity','render','{"pattern":"{:f}","args":[{"type":"qfloat","hi":"0","lo":"-inf"}]}','-inf'),
    ('native_qfloat_same_infinities','render','{"pattern":"{:e}","args":[{"type":"qfloat","hi":"inf","lo":"inf"}]}','inf'),
    ('native_qfloat_opposite_infinities','render','{"pattern":"{:g}","args":[{"type":"qfloat","hi":"inf","lo":"-inf"}]}','nan'),
    ('native_qfloat_nan','render','{"pattern":"{:f}","args":[{"type":"qfloat","hi":"nan","lo":"0"}]}','nan'),
    ('native_qfloat_negative_nan','render','{"pattern":"{:F}","args":[{"type":"qfloat","hi":"-nan","lo":"0"}]}','-NAN'),
    ('native_complex_sign','render','{"pattern":"{:+}","args":[{"type":"complex","value":"(1,2)"}]}','+1 + 2i'),
    ('native_exact_number','render','{"pattern":"{}","args":[{"type":"number","value":"1234567890123456789012345678901234567890"}]}','1234567890123456789012345678901234567890'),
    ('native_fraction_precision','render','{"pattern":"{:.3n}","args":[{"type":"number","value":"5/6"}]}','⅚'),
    ('native_complex_rational','render','{"pattern":"{}","args":[{"type":"number","value":"1/3+2/5i"}]}','⅓ + ⅖i'),
    ('native_complex_rational_scientific','render','{"pattern":"{:.2N}","args":[{"type":"number","value":"1/3+2/5i"}]}','3.33E-01 + 4.00E-01i'),
    ('native_complex_rational_precision','render','{"pattern":"{:.2n}","args":[{"type":"number","value":"1/3+2/5i"}]}','⅓ + ⅖i'),
    ('native_complex_rational_negative','render','{"pattern":"{}","args":[{"type":"number","value":"-1/3-2/5i"}]}','-⅓ - ⅖i'),
    ('native_complex_exact_unit','render','{"pattern":"{}","args":[{"type":"number","value":"1+i"}]}','1 + i'),
    ('native_complex_exact_scientific_unit','render','{"pattern":"{:.2N}","args":[{"type":"number","value":"1+i"}]}','1.00E+00 + i'),
    ('native_complex_pure_fraction','render','{"pattern":"{}","args":[{"type":"number","value":"1/3i"}]}','⅓i'),
    ('native_complex_wide_exact','render','{"pattern":"{}","args":[{"type":"number","value":"123456789012345678901234567890+1/3i"}]}','123456789012345678901234567890 + ⅓i'),
    ('native_positive_rational','render','{"pattern":"{}","args":[{"type":"number","value":"+1/3"}]}','⅓'),
    ('native_positive_unicode_rational','render','{"pattern":"{}","args":[{"type":"number","value":"+⅓"}]}','⅓'),
    ('native_complex_inexact_precision','render','{"pattern":"{:.2N}","args":[{"type":"number","value":"1.25+2.5i"}]}','1.25E+00 + 2.50E+00i'),
    ('native_number_scientific','render','{"pattern":"{:.3N}","args":[{"type":"number","value":"1.25"}]}','1.250E+00'),
    ('error_open_brace','error','{"pattern":"{","args":[]}','syntax'),
    ('error_close_brace','error','{"pattern":"}","args":[]}','syntax'),
    ('error_nested','error','{"pattern":"{0:{1}}","args":[{"type":"int","value":"1"},{"type":"int","value":"2"}]}','syntax'),
    ('error_mixed_indexing','error','{"pattern":"{} {0}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('error_mixed_reverse','error','{"pattern":"{0} {}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('error_missing_named','error','{"pattern":"{absent}","args":[]}','missing'),
    ('error_missing_position','error','{"pattern":"{1}","args":[{"type":"int","value":"1"}]}','missing'),
    ('error_missing_automatic','error','{"pattern":"{}","args":[]}','missing'),
    ('error_duplicate_named','error','{"pattern":"{x}","args":[{"type":"int","name":"x","value":"1"},{"type":"int","name":"x","value":"2"}]}','ambiguous'),
    ('error_unknown_presentation','error','{"pattern":"{:unknown}","args":[{"type":"int","value":"1"}]}','type'),
    ('error_string_numeric','error','{"pattern":"{:f}","args":[{"type":"text","value":"text"}]}','type'),
    ('error_integer_float','error','{"pattern":"{:.2f}","args":[{"type":"int","value":"1"}]}','type'),
    ('error_integer_precision','error','{"pattern":"{:.2d}","args":[{"type":"int","value":"1"}]}','type'),
    ('error_string_sign','error','{"pattern":"{:+s}","args":[{"type":"text","value":"text"}]}','type'),
    ('error_string_zero','error','{"pattern":"{:05s}","args":[{"type":"text","value":"text"}]}','type'),
    ('error_integer_alternate','error','{"pattern":"{:#d}","args":[{"type":"int","value":"1"}]}','type'),
    ('error_number_presentation','error','{"pattern":"{:f}","args":[{"type":"number","value":"1/3"}]}','type'),
    ('error_precision_missing','error','{"pattern":"{:.f}","args":[{"type":"double","value":"1"}]}','syntax'),
    ('error_precision_negative','error','{"pattern":"{:.-1f}","args":[{"type":"double","value":"1"}]}','syntax'),
    ('error_precision_range','error','{"pattern":"{:.10001f}","args":[{"type":"double","value":"1"}]}','range'),
    ('error_width_range','error','{"pattern":"{:2147483648}","args":[{"type":"int","value":"1"}]}','range'),
    ('error_index_overflow','error','{"pattern":"{99999999999999999999999999999}","args":[]}','range'),
    ('error_nonascii_fill','error','{"pattern":"{:🙂>8}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('error_surrogate_character','error','{"pattern":"{:c}","args":[{"type":"int","value":"55296"}]}','argument'),
    ('error_large_character','error','{"pattern":"{:c}","args":[{"type":"uint","value":"1114112"}]}','argument'),
    ('error_negative_character','error','{"pattern":"{:c}","args":[{"type":"int","value":"-1"}]}','argument'),
    ('error_encoded_padding_overflow','error','{"pattern":"{:2147483647}","args":[{"type":"text","value":"Ω"}]}','range')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Exact binary-component decimal references independently evaluated using 2304-bit MPFR, ties to even.
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_000','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_001','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_002','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_003','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1.000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_004','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1.000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_005','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_006','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1.00000000000000000086736173798840355')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_007','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1.00000000000000000086736173798840355e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_008','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1.0000000000000000008673617379884035')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_009','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1.000000000000000000867361737988403547205962240695953369140625000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_010','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1.000000000000000000867361737988403547205962240695953369140625000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_011','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x1p-60"}]}','1.000000000000000000867361737988403547205962240695953369140625')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_012','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_013','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','1e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_014','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_015','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','1.000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_016','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','1.000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_017','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_018','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','0.99999999999999999913263826201159645')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_019','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','9.99999999999999999132638262011596453e-01')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_020','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','0.99999999999999999913263826201159645')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_021','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','0.999999999999999999132638262011596452794037759304046630859375000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_022','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','9.999999999999999991326382620115964527940377593040466308593750000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e-01')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_023','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p-60"}]}','0.999999999999999999132638262011596452794037759304046630859375')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_024','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_025','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_026','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_027','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.500000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_028','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.500000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_029','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_030','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.50000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_031','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.50000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_032','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_033','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.500000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_034','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.500000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_035','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1.4p+1","lo":"0x0p+0"}]}','2.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_036','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','4')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_037','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','4e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_038','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','4')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_039','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.500000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_040','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.500000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_041','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_042','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.50000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_043','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.50000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_044','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_045','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.500000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_046','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.500000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_047','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1.cp+1","lo":"0x0p+0"}]}','3.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_048','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_049','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','2e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_050','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','2e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_051','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368.000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_052','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','1.797693e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_053','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','1.79769e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_054','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368.00000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_055','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','1.79769313486231570814527423731704357e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_056','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','1.7976931348623157081452742373170436e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_057','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_058','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','1.797693134862315708145274237317043567980705675258449965989174768031572607800285387605895586327668781715404589535143824642343213268894641827684675467035375169860499105765512820762454900903893289440758685084551339423045832369032229481658085593321233482747978262041447231687381771809192998812504040261841248583680000000000000000e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_059','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"0x0p+0"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_060','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_061','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','5e-324')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_062','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','5e-324')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_063','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','0.000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_064','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','4.940656e-324')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_065','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','4.94066e-324')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_066','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','0.00000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_067','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','4.94065645841246544176568792868221372e-324')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_068','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','4.9406564584124654417656879286822137e-324')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_069','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','0.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000005')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_070','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','4.940656458412465441765687928682213723650598026143247644255856825006755072702087518652998363616359923797965646954457177309266567103559397963987747960107818781263007131903114045278458171678489821036887186360569987307230500063874091535649843873124733972731696151400317153853980741262385655911710266585566867681870395603106249319e-324')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_071','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x0.0000000000001p-1022","lo":"0x0p+0"}]}','4.94065645841246544176568792868221372365059802614324764425585682500675507270208751865299836361635992379796564695445717730926656710355939796398774796010781878126300713190311404527845817167848982103688718636056998730723050006387409153564984387312473397273169615140031715385398074126238565591171026658556686768187039560310624932e-324')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_072','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_073','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_074','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_075','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1.000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_076','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1.000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_077','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_078','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1.00000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_079','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1.00000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_080','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_081','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000005')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_082','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000005e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_083','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"0x0.0000000000001p-1022"}]}','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_084','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_085','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','2e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_086','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','2e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_087','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368.000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_088','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','1.797693e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_089','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','1.79769e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_090','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368.00000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_091','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','1.79769313486231570814527423731704357e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_092','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','1.7976931348623157081452742373170436e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_093','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858367.999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999999995')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_094','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','1.797693134862315708145274237317043567980705675258449965989174768031572607800285387605895586327668781715404589535143824642343213268894641827684675467035375169860499105765512820762454900903893289440758685084551339423045832369032229481658085593321233482747978262041447231687381771809192998812504040261841248583680000000000000000e+308')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_095','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1.fffffffffffffp+1023","lo":"-0x0.0000000000001p-1022"}]}','179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_096','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_097','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_098','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_099','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0.000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_100','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0.000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_101','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_102','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0.00000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_103','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0.00000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_104','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_105','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_106','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_107','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"-0x0p+0","lo":"-0x0p+0"}]}','-0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_108','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_109','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_110','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_111','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0.000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_112','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0.000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_113','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_114','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0.00000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_115','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0.00000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_116','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_117','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_118','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_119','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1p+0","lo":"-0x1p+0"}]}','0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_120','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_121','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_122','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_123','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.500000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_124','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.500000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_125','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_126','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.50000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_127','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.50000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_128','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_129','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.500000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_130','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.500000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_131','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x0p+0","lo":"-0x1.4p+1"}]}','-2.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_132','render','{"pattern":"{:.0f}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','10')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_133','render','{"pattern":"{:.0e}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','1e+01')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_134','render','{"pattern":"{:.0g}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','1e+01')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_135','render','{"pattern":"{:.6f}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.999000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_136','render','{"pattern":"{:.6e}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.999000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_137','render','{"pattern":"{:.6g}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.999')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_138','render','{"pattern":"{:.35f}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.99900000000000055422333389287814498')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_139','render','{"pattern":"{:.35e}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.99900000000000055422333389287814498e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_140','render','{"pattern":"{:.35g}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.999000000000000554223333892878145')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_141','render','{"pattern":"{:.324f}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.999000000000000554223333892878144979476928710937500000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_142','render','{"pattern":"{:.324e}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.999000000000000554223333892878144979476928710937500000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('decimal_reference_143','render','{"pattern":"{:.324g}","args":[{"type":"qfloat","hi":"0x1.3ff7ced916873p+3","lo":"0x0p+0"}]}','9.9990000000000005542233338928781449794769287109375')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_unambiguous_date','render','{"pattern":"{:yyyy-MM-dd hh:mm:ss}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','2026-02-10 13:05:06'),
    ('mask_month_after_hour','render','{"pattern":"{:hh:MM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','13:02'),
    ('mask_month_before_second','render','{"pattern":"{:MM:ss}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','02:06'),
    ('mask_minute_in_date','render','{"pattern":"{:yyyy-mm-dd}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','2026-05-10'),
    ('mask_month_plain','render','{"pattern":"{:M}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','2'),
    ('mask_minute_plain','render','{"pattern":"{:m}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','5'),
    ('mask_month_short','render','{"pattern":"{:MMM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','Feb'),
    ('mask_month_long','render','{"pattern":"{:MMMM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','February'),
    ('mask_month_initial','render','{"pattern":"{:MMMMM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','F'),
    ('mask_literal_words','render','{"pattern":"{:do \"day of month\" MM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','10th day of month 02'),
    ('mask_literal_words_superscript','render','{"pattern":"{:do^ \"day of month\" MM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','10ᵗʰ day of month 02'),
    ('mask_error_explicit__month_0_','error','{"pattern":"{:mask:[month:0]}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','syntax'),
    ('mask_error_explicit__month_6_','error','{"pattern":"{:mask:[month:6]}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','syntax'),
    ('mask_error_explicit__minute_3_','error','{"pattern":"{:mask:[minute:3]}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','syntax'),
    ('mask_error_explicit__month_two_','error','{"pattern":"{:mask:[month:two]}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
-- MARS ordinal extensions cover every day, including the teen suffix exceptions.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('ordinal_ordinary_01','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-01"}]}','1st'),
    ('ordinal_superscript_01','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-01"}]}','1ˢᵗ'),
    ('ordinal_ordinary_02','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-02"}]}','2nd'),
    ('ordinal_superscript_02','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-02"}]}','2ⁿᵈ'),
    ('ordinal_ordinary_03','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-03"}]}','3rd'),
    ('ordinal_superscript_03','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-03"}]}','3ʳᵈ'),
    ('ordinal_ordinary_04','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-04"}]}','4th'),
    ('ordinal_superscript_04','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-04"}]}','4ᵗʰ'),
    ('ordinal_ordinary_05','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-05"}]}','5th'),
    ('ordinal_superscript_05','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-05"}]}','5ᵗʰ'),
    ('ordinal_ordinary_06','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-06"}]}','6th'),
    ('ordinal_superscript_06','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-06"}]}','6ᵗʰ'),
    ('ordinal_ordinary_07','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-07"}]}','7th'),
    ('ordinal_superscript_07','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-07"}]}','7ᵗʰ'),
    ('ordinal_ordinary_08','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-08"}]}','8th'),
    ('ordinal_superscript_08','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-08"}]}','8ᵗʰ'),
    ('ordinal_ordinary_09','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-09"}]}','9th'),
    ('ordinal_superscript_09','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-09"}]}','9ᵗʰ'),
    ('ordinal_ordinary_10','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-10"}]}','10th'),
    ('ordinal_superscript_10','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-10"}]}','10ᵗʰ'),
    ('ordinal_ordinary_11','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-11"}]}','11th'),
    ('ordinal_superscript_11','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-11"}]}','11ᵗʰ'),
    ('ordinal_ordinary_12','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-12"}]}','12th'),
    ('ordinal_superscript_12','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-12"}]}','12ᵗʰ'),
    ('ordinal_ordinary_13','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-13"}]}','13th'),
    ('ordinal_superscript_13','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-13"}]}','13ᵗʰ'),
    ('ordinal_ordinary_14','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-14"}]}','14th'),
    ('ordinal_superscript_14','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-14"}]}','14ᵗʰ'),
    ('ordinal_ordinary_15','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-15"}]}','15th'),
    ('ordinal_superscript_15','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-15"}]}','15ᵗʰ'),
    ('ordinal_ordinary_16','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-16"}]}','16th'),
    ('ordinal_superscript_16','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-16"}]}','16ᵗʰ'),
    ('ordinal_ordinary_17','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-17"}]}','17th'),
    ('ordinal_superscript_17','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-17"}]}','17ᵗʰ'),
    ('ordinal_ordinary_18','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-18"}]}','18th'),
    ('ordinal_superscript_18','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-18"}]}','18ᵗʰ'),
    ('ordinal_ordinary_19','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-19"}]}','19th'),
    ('ordinal_superscript_19','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-19"}]}','19ᵗʰ'),
    ('ordinal_ordinary_20','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-20"}]}','20th'),
    ('ordinal_superscript_20','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-20"}]}','20ᵗʰ'),
    ('ordinal_ordinary_21','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-21"}]}','21st'),
    ('ordinal_superscript_21','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-21"}]}','21ˢᵗ'),
    ('ordinal_ordinary_22','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-22"}]}','22nd'),
    ('ordinal_superscript_22','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-22"}]}','22ⁿᵈ'),
    ('ordinal_ordinary_23','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-23"}]}','23rd'),
    ('ordinal_superscript_23','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-23"}]}','23ʳᵈ'),
    ('ordinal_ordinary_24','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-24"}]}','24th'),
    ('ordinal_superscript_24','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-24"}]}','24ᵗʰ'),
    ('ordinal_ordinary_25','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-25"}]}','25th'),
    ('ordinal_superscript_25','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-25"}]}','25ᵗʰ'),
    ('ordinal_ordinary_26','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-26"}]}','26th'),
    ('ordinal_superscript_26','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-26"}]}','26ᵗʰ'),
    ('ordinal_ordinary_27','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-27"}]}','27th'),
    ('ordinal_superscript_27','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-27"}]}','27ᵗʰ'),
    ('ordinal_ordinary_28','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-28"}]}','28th'),
    ('ordinal_superscript_28','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-28"}]}','28ᵗʰ'),
    ('ordinal_ordinary_29','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-29"}]}','29th'),
    ('ordinal_superscript_29','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-29"}]}','29ᵗʰ'),
    ('ordinal_ordinary_30','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-30"}]}','30th'),
    ('ordinal_superscript_30','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-30"}]}','30ᵗʰ'),
    ('ordinal_ordinary_31','render','{"pattern":"{:do}","args":[{"type":"datetime","value":"2026-01-31"}]}','31st'),
    ('ordinal_superscript_31','render','{"pattern":"{:do^}","args":[{"type":"datetime","value":"2026-01-31"}]}','31ˢᵗ')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_currency_unicode_literal','render','{"pattern":"{:mask:€0.00}","args":[{"type":"double","value":"1.25"}]}','€1.25')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_date_unicode_literal','render','{"pattern":"{:mask:yyyy年mm月dd日}","args":[{"type":"datetime","value":"2026-06-10"}]}','2026年06月10日')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_fraction_integral','render','{"pattern":"{:mask:# ?/?}","args":[{"type":"double","value":"2"}]}','2    '),
    ('mask_fraction_round_integral','render','{"pattern":"{:mask:# ?/?}","args":[{"type":"double","value":"1.9999"}]}','2    '),
    ('mask_fraction_mandatory','render','{"pattern":"{:mask:0 0/0}","args":[{"type":"double","value":"2"}]}','2 0/1'),
    ('mask_fraction_three_places','render','{"pattern":"{:mask:# ???/???}","args":[{"type":"number","value":"7/13"}]}','   7/ 13'),
    ('mask_fraction_half','render','{"pattern":"{:mask:# ?/?}","args":[{"type":"number","value":"1/2"}]}',' 1/2'),
    ('mask_serial_leap_round','render','{"pattern":"{:mask:yyyy-mm-dd hh:mm:ss}","args":[{"type":"double","value":"59.999999"}]}','1900-02-29 00:00:00'),
    ('mask_serial_fiction_round','render','{"pattern":"{:mask:yyyy-mm-dd hh:mm:ss}","args":[{"type":"double","value":"60.999999"}]}','1900-03-01 00:00:00'),
    ('mask_date_leap','render','{"pattern":"{:mask:dddd, dd mmmm yyyy}","args":[{"type":"datetime","value":"2024-02-29"}]}','Thursday, 29 February 2024'),
    ('mask_date_minute_hour','render','{"pattern":"{:mask:hh:mm}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','13:05'),
    ('mask_date_fractions_nine','render','{"pattern":"{:mask:ss.000000000}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','06.125000000'),
    ('mask_date_fraction_carry','render','{"pattern":"{:mask:hh:mm:ss.00}","args":[{"type":"datetime","value":"2026-06-10T13:59:59.999"}]}','14:00:00.00'),
    ('mask_colour_blue','render','{"pattern":"{:mask:[Blue]0}","args":[{"type":"int","value":"2"}]}','[34m2[0m'),
    ('mask_colour_text','render','{"pattern":"{:mask:0;0;0;[Green]\"hello \"@}","args":[{"type":"string","value":"Ada"}]}','[32mhello Ada[0m'),
    ('mask_repeat_suffix','render','{"pattern":"{:>8:mask:0*-}","args":[{"type":"int","value":"12"}]}','12------'),
    ('mask_repeat_unicode','render','{"pattern":"{:>8:mask:*🙂0}","args":[{"type":"int","value":"12"}]}','🙂🙂🙂🙂🙂🙂12'),
    ('mask_repeat_coloured','render','{"pattern":"{:>8:mask:[Red]*-0}","args":[{"type":"int","value":"12"}]}','[31m------12[0m'),
    ('mask_mpfr_precise','render','{"pattern":"{:mask:0.000000000000000000000000000000000000000000000000000000000000}","args":[{"type":"number","value":"1.000000000000000000000000000000000000000000000000000000000001","digits":"100"}]}','1.000000000000000000000000000000000000000000000000000000000001'),
    ('mask_mpfr_half_away','render','{"pattern":"{:mask:0.00}","args":[{"type":"number","value":"0.125","digits":"100"}]}','0.13'),
    ('mask_mpfr_general','render','{"pattern":"{:mask:General}","args":[{"type":"number","value":"1.25","digits":"100"}]}','1.25'),
    ('mask_condition_less_equal','render','{"pattern":"{:mask:[<=2]\"yes\";\"no\"}","args":[{"type":"int","value":"2"}]}','yes'),
    ('mask_condition_exponent','render','{"pattern":"{:mask:[>=1E3]\"large\";\"small\"}","args":[{"type":"int","value":"1000"}]}','large'),
    ('mask_condition_exact_small','render','{"pattern":"{:mask:[<0.000000000000000000000000000001]\"small\";\"other\"}","args":[{"type":"number","value":"1/10000000000000000000000000000000"}]}','small'),
    ('mask_boolean','render','{"pattern":"{:mask:0}","args":[{"type":"bool","value":true}]}','1'),
    ('mask_number_real_complex','render','{"pattern":"{:mask:0.00}","args":[{"type":"number","value":"1.25+0i"}]}','1.25'),
    ('mask_notation','render','{"pattern":"{:latex}","args":[{"type":"TeX","value":"1/2"}]}','\frac{1}{2}'),
    ('mask_expression_native','render','{"pattern":"{:unbound}","args":[{"type":"expression","value":"x^2 + 1"}]}','x² + 1'),
    ('mask_equation_native','render','{"pattern":"{:unbound}","args":[{"type":"equation","value":"x^2 = 4"}]}','x² = 4')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
-- spreadsheet cell format mask custom codes use independent expected values; the C fixture retains ownership and assertions.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_fixed','render','{"pattern":"{:mask:0.00}","args":[{"type":"double","value":"1234.5"}]}','1234.50'),
    ('mask_grouping','render','{"pattern":"{:mask:#,##0.00}","args":[{"type":"double","value":"1234.5"}]}','1,234.50'),
    ('mask_integer_exact','render','{"pattern":"{:mask:#,##0}","args":[{"type":"number","value":"123456789012345678901234567890"}]}','123,456,789,012,345,678,901,234,567,890'),
    ('mask_unsigned_exact','render','{"pattern":"{:mask:0}","args":[{"type":"uint","value":"18446744073709551615"}]}','18446744073709551615'),
    ('mask_int_min','render','{"pattern":"{:mask:0}","args":[{"type":"int","value":"-9223372036854775808"}]}','-9223372036854775808'),
    ('mask_mandatory','render','{"pattern":"{:mask:000000}","args":[{"type":"int","value":"42"}]}','000042'),
    ('mask_optional','render','{"pattern":"{:mask:#}","args":[{"type":"int","value":"0"}]}',''),
    ('mask_optional_space','render','{"pattern":"{:mask:???}","args":[{"type":"int","value":"0"}]}','   '),
    ('mask_fractional_optional','render','{"pattern":"{:mask:0.0#}","args":[{"type":"double","value":"1.5"}]}','1.5'),
    ('mask_fractional_space','render','{"pattern":"{:mask:0.0?}","args":[{"type":"double","value":"1.5"}]}','1.5 '),
    ('mask_half_away','render','{"pattern":"{:mask:0}","args":[{"type":"double","value":"2.5"}]}','3'),
    ('mask_half_negative','render','{"pattern":"{:mask:0}","args":[{"type":"double","value":"-2.5"}]}','-3'),
    ('mask_round_carry','render','{"pattern":"{:mask:0.00}","args":[{"type":"double","value":"9.999"}]}','10.00'),
    ('mask_percent','render','{"pattern":"{:mask:0.0%}","args":[{"type":"double","value":"0.125"}]}','12.5%'),
    ('mask_repeated_percent','render','{"pattern":"{:mask:0%%}","args":[{"type":"double","value":"0.125"}]}','1250%%'),
    ('mask_scale_thousand','render','{"pattern":"{:mask:0.00,}","args":[{"type":"double","value":"1234.5"}]}','1.23'),
    ('mask_scale_million','render','{"pattern":"{:mask:#,##0,,}","args":[{"type":"double","value":"1234567890"}]}','1,235'),
    ('mask_scale_before_decimal','render','{"pattern":"{:mask:#,##0,.0}","args":[{"type":"double","value":"1234567"}]}','1,234.6'),
    ('mask_scientific','render','{"pattern":"{:mask:0.00E+00}","args":[{"type":"double","value":"1234.5"}]}','1.23E+03'),
    ('mask_scientific_minus','render','{"pattern":"{:mask:0.00E-00}","args":[{"type":"double","value":"1234.5"}]}','1.23E03'),
    ('mask_small_scientific','render','{"pattern":"{:mask:0.00e+00}","args":[{"type":"double","value":"0.00125"}]}','1.25e-03'),
    ('mask_engineering','render','{"pattern":"{:mask:##0.0E+0}","args":[{"type":"double","value":"12345"}]}','12.3E+3'),
    ('mask_scientific_carry','render','{"pattern":"{:mask:0.0E+00}","args":[{"type":"double","value":"9.999"}]}','1.0E+01'),
    ('mask_mixed_fraction','render','{"pattern":"{:mask:# ?/?}","args":[{"type":"double","value":"1.25"}]}','1 1/4'),
    ('mask_improper_fraction','render','{"pattern":"{:mask:??/??}","args":[{"type":"double","value":"1.25"}]}',' 5/ 4'),
    ('mask_fixed_fraction','render','{"pattern":"{:mask:# ?/8}","args":[{"type":"double","value":"1.25"}]}','1 2/8'),
    ('mask_two_digit_fraction','render','{"pattern":"{:mask:# ??/??}","args":[{"type":"number","value":"1/3"}]}','  1/ 3'),
    ('mask_qfloat_precision','render','{"pattern":"{:mask:0.000000000000000000000000000000}","args":[{"type":"qfloat","value":"1.000000000000000000000000000001"}]}','1.000000000000000000000000000001'),
    ('mask_rational_precision','render','{"pattern":"{:mask:0.00000000000000000000}","args":[{"type":"number","value":"1/3"}]}','0.33333333333333333333'),
    ('mask_rational_half','render','{"pattern":"{:mask:0.0}","args":[{"type":"number","value":"1/20"}]}','0.1'),
    ('mask_positive_section','render','{"pattern":"{:mask:+0.00;(0.00);\"zero\"}","args":[{"type":"double","value":"1.25"}]}','+1.25'),
    ('mask_negative_section','render','{"pattern":"{:mask:+0.00;(0.00);\"zero\"}","args":[{"type":"double","value":"-1.25"}]}','(1.25)'),
    ('mask_zero_section','render','{"pattern":"{:mask:+0.00;(0.00);\"zero\"}","args":[{"type":"double","value":"0"}]}','zero'),
    ('mask_negative_zero_section','render','{"pattern":"{:mask:+0.00;(0.00);\"zero\"}","args":[{"type":"double","value":"-0"}]}','zero'),
    ('mask_negative_zero_single','render','{"pattern":"{:mask:0.00}","args":[{"type":"double","value":"-0"}]}','-0.00'),
    ('mask_two_section_zero','render','{"pattern":"{:mask:0.0;(0.0)}","args":[{"type":"double","value":"-0"}]}','0.0'),
    ('mask_empty_section','render','{"pattern":"{:mask:0;;}","args":[{"type":"double","value":"-1"}]}',''),
    ('mask_hidden_number','render','{"pattern":"{:mask:;;;}","args":[{"type":"double","value":"1"}]}',''),
    ('mask_text_section','render','{"pattern":"{:mask:0;0;0;\"name: \"@}","args":[{"type":"string","value":"Ada"}]}','name: Ada'),
    ('mask_text_only','render','{"pattern":"{:mask:\"[\"@\"]\"}","args":[{"type":"text","value":"Ada"}]}','[Ada]'),
    ('mask_text_no_section','render','{"pattern":"{:mask:0.00}","args":[{"type":"text","value":"Ada"}]}','Ada'),
    ('mask_hidden_text','render','{"pattern":"{:mask:;;;}","args":[{"type":"string","value":"Ada"}]}',''),
    ('mask_condition_lt','render','{"pattern":"{:mask:[<10]\"small\";[>=10]0.0}","args":[{"type":"double","value":"2"}]}','small'),
    ('mask_condition_ge','render','{"pattern":"{:mask:[<10]\"small\";[>=10]0.0}","args":[{"type":"double","value":"12"}]}','12.0'),
    ('mask_condition_ne','render','{"pattern":"{:mask:[<>0]0.00;\"zero\"}","args":[{"type":"double","value":"0"}]}','zero'),
    ('mask_condition_exact','render','{"pattern":"{:mask:[>9007199254740992]\"large\";\"other\"}","args":[{"type":"number","value":"9007199254740993"}]}','large'),
    ('mask_condition_negative','render','{"pattern":"{:mask:[<-2]0.0;[>2]0.0;\"middle\"}","args":[{"type":"double","value":"-3"}]}','-3.0'),
    ('mask_condition_fallback','render','{"pattern":"{:mask:[<-2]0.0;[>2]0.0;\"middle\"}","args":[{"type":"double","value":"0"}]}','middle'),
    ('mask_condition_no_match','render','{"pattern":"{:mask:[<0]0}","args":[{"type":"double","value":"1"}]}','########'),
    ('mask_colour_red','render','{"pattern":"{:mask:[Red]0.00}","args":[{"type":"double","value":"1.25"}]}','[31m1.25[0m'),
    ('mask_colour_negative','render','{"pattern":"{:mask:0.00;[Red](0.00)}","args":[{"type":"double","value":"-1.25"}]}','[31m(1.25)[0m'),
    ('mask_colour_palette','render','{"pattern":"{:mask:[Color3]0}","args":[{"type":"int","value":"2"}]}','[38;2;255;0;0m2[0m'),
    ('mask_colour_width','render','{"pattern":"{:>10:mask:[Red]0.00}","args":[{"type":"double","value":"1.25"}]}','      [31m1.25[0m'),
    ('mask_repeat_width','render','{"pattern":"{:>10:mask:*-0.00}","args":[{"type":"double","value":"1.25"}]}','------1.25'),
    ('mask_repeat_no_width','render','{"pattern":"{:mask:*-0.00}","args":[{"type":"double","value":"1.25"}]}','1.25'),
    ('mask_spacing','render','{"pattern":"{:mask:0.00_)}","args":[{"type":"double","value":"1.25"}]}','1.25 '),
    ('mask_currency','render','{"pattern":"{:mask:[$£-809]#,##0.00}","args":[{"type":"double","value":"1234.5"}]}','£1,234.50'),
    ('mask_quoted_literal','render','{"pattern":"{:mask:\"value: \"0.0\" kg\"}","args":[{"type":"double","value":"1.5"}]}','value: 1.5 kg'),
    ('mask_quoted_braces','render','{"pattern":"{:mask:\"{x}=\"0}","args":[{"type":"int","value":"2"}]}','{x}=2'),
    ('mask_escaped_braces','render','{"pattern":"{:mask:\\{0\\}}","args":[{"type":"int","value":"2"}]}','{2}'),
    ('mask_escaped_semicolon','render','{"pattern":"{:mask:0\\;0}","args":[{"type":"int","value":"12"}]}','1;2'),
    ('mask_general','render','{"pattern":"{:mask:General}","args":[{"type":"double","value":"1.25"}]}','1.25'),
    ('mask_general_integer','render','{"pattern":"{:mask:General}","args":[{"type":"number","value":"123456789012345678901234567890"}]}','1.2345678901234567890123456789E+29'),
    ('mask_date_iso','render','{"pattern":"{:mask:yyyy-mm-dd hh:mm:ss.000}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','2026-06-10 13:05:06.125'),
    ('mask_date_names','render','{"pattern":"{:mask:dddd, d mmmm yyyy}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','Wednesday, 10 June 2026'),
    ('mask_date_abbreviated','render','{"pattern":"{:mask:ddd, dd mmm yy}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','Wed, 10 Jun 26'),
    ('mask_date_month_initial','render','{"pattern":"{:mask:mmmmm}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','J'),
    ('mask_date_twelve','render','{"pattern":"{:mask:h:mm:ss AM/PM}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','1:05:06 PM'),
    ('mask_date_period_short','render','{"pattern":"{:mask:hh:mm A/P}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','01:05 P'),
    ('mask_date_period_lower','render','{"pattern":"{:mask:hh:mm am/pm}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','01:05 pm'),
    ('mask_date_minute_context','render','{"pattern":"{:mask:mm:ss}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','05:06'),
    ('mask_date_month_context','render','{"pattern":"{:mask:mm-dd}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','06-10'),
    ('mask_date_single_day','render','{"pattern":"{:mask:d}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','10'),
    ('mask_date_single_month','render','{"pattern":"{:mask:m}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','6'),
    ('mask_date_single_second','render','{"pattern":"{:mask:s}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','6'),
    ('mask_date_long_date','render','{"pattern":"{:mask:[$-F800]}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','Wednesday, June 10, 2026'),
    ('mask_date_long_time','render','{"pattern":"{:mask:[$-F400]}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','13:05:06'),
    ('mask_date_native_iso','render','{"pattern":"{:iso}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','2026-06-10T13:05:06'),
    ('mask_date_midnight','render','{"pattern":"{:mask:h:mm AM/PM}","args":[{"type":"datetime","value":"2026-06-10T00:05:00"}]}','12:05 AM'),
    ('mask_date_round_day','render','{"pattern":"{:mask:yyyy-mm-dd hh:mm:ss}","args":[{"type":"datetime","value":"2026-12-31T23:59:59.75"}]}','2027-01-01 00:00:00'),
    ('mask_serial_epoch','render','{"pattern":"{:mask:yyyy-mm-dd}","args":[{"type":"int","value":"1"}]}','1900-01-01'),
    ('mask_serial_leap','render','{"pattern":"{:mask:yyyy-mm-dd}","args":[{"type":"int","value":"60"}]}','1900-02-29'),
    ('mask_serial_after_leap','render','{"pattern":"{:mask:yyyy-mm-dd}","args":[{"type":"int","value":"61"}]}','1900-03-01'),
    ('mask_serial_zero','render','{"pattern":"{:mask:yyyy-mm-dd}","args":[{"type":"int","value":"0"}]}','1900-01-00'),
    ('mask_serial_weekday','render','{"pattern":"{:mask:dddd}","args":[{"type":"int","value":"1"}]}','Sunday'),
    ('mask_serial_negative','render','{"pattern":"{:mask:yyyy-mm-dd}","args":[{"type":"int","value":"-1"}]}','########'),
    ('mask_elapsed_hours','render','{"pattern":"{:mask:[h]:mm:ss}","args":[{"type":"double","value":"1.5"}]}','36:00:00'),
    ('mask_elapsed_minutes','render','{"pattern":"{:mask:[m]:ss}","args":[{"type":"double","value":"1.5"}]}','2160:00'),
    ('mask_elapsed_seconds','render','{"pattern":"{:mask:[s].000}","args":[{"type":"double","value":"0.5"}]}','43200.000'),
    ('mask_complex_real','render','{"pattern":"{:mask:0.00}","args":[{"type":"complex","value":"(1.25,0)"}]}','1.25'),
    ('mask_error_fifth_section','error','{"pattern":"{:mask:0;0;0;@;0}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('mask_error_bad_condition','error','{"pattern":"{:mask:[<oops]0}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('mask_error_bad_colour','error','{"pattern":"{:mask:[Color57]0}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('mask_error_unclosed_bracket','error','{"pattern":"{:mask:[Red0}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('mask_error_bad_escape','error','{"pattern":"{:mask:0\\}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('mask_error_complex_nonreal','error','{"pattern":"{:mask:0.00}","args":[{"type":"complex","value":"(1,2)"}]}','type'),
    ('mask_error_pointer','error','{"pattern":"{:mask:0.00}","args":[{"type":"pointer","value":null}]}','type'),
    ('mask_error_excess_decimals','error','{"pattern":"{:mask:0.0.0}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('mask_error_bad_scientific','error','{"pattern":"{:mask:0E+}","args":[{"type":"int","value":"1"}]}','syntax'),
    ('mask_error_unsupported_calendar','error','{"pattern":"{:mask:[~japanese]yyyy}","args":[{"type":"datetime","value":"2026-06-10T13:05:06.125"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('native_text_precision_zeroes','render','{"pattern":"{:.00s}","args":[{"type":"text","value":"🙂"}]}',''),
    ('native_text_precision_width','render','{"pattern":"{:>4.000s}","args":[{"type":"string","value":"Ada"}]}','    '),
    ('native_month_two','render','{"pattern":"{:MM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','02'),
    ('native_minute_two','render','{"pattern":"{:mm}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','05'),
    ('native_lowercase_m_is_minute','render','{"pattern":"{:yyyy-mm-dd}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','2026-05-10'),
    ('native_case_sensitive_datetime','render','{"pattern":"{:yyyy-MM-dd hh:mm:ss}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','2026-02-10 13:05:06'),
    ('native_lower_period','render','{"pattern":"{:h:mm am/pm}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','1:05 pm'),
    ('native_upper_period','render','{"pattern":"{:h:mm AM/PM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','1:05 PM'),
    ('mask_uppercase_context_minutes','render','{"pattern":"{:mask:yyyy-mm-dd hh:MM:ss}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','2026-02-10 13:05:06')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('native_adjacent_lower_period','render','{"pattern":"{:h:mm:ssam/pm}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','1:05:06pm'),
    ('native_adjacent_upper_period','render','{"pattern":"{:h:mm:ssAM/PM}","args":[{"type":"datetime","value":"2026-02-10T13:05:06"}]}','1:05:06PM'),
    ('native_adjacent_midnight','render','{"pattern":"{:h:mm:ssam/pm}","args":[{"type":"datetime","value":"2026-02-10T00:05:06"}]}','12:05:06am')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('native_coloured_string_width','render','{"pattern":"{:>10s}","args":[{"type":"text","value":"\u001b[31m1.25\u001b[0m"}]}','      [31m1.25[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Preserve the original eight terminal colour selections, mixed case and checked non-members.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_colour_hash_black','render','{"pattern":"{:mask:[Black]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[30m2'||char(27)||'[0m'),
    ('mask_colour_hash_blue','render','{"pattern":"{:mask:[Blue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[34m2'||char(27)||'[0m'),
    ('mask_colour_hash_cyan','render','{"pattern":"{:mask:[Cyan]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[36m2'||char(27)||'[0m'),
    ('mask_colour_hash_green','render','{"pattern":"{:mask:[Green]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[32m2'||char(27)||'[0m'),
    ('mask_colour_hash_magenta','render','{"pattern":"{:mask:[Magenta]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[35m2'||char(27)||'[0m'),
    ('mask_colour_hash_red','render','{"pattern":"{:mask:[Red]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[31m2'||char(27)||'[0m'),
    ('mask_colour_hash_white','render','{"pattern":"{:mask:[White]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[37m2'||char(27)||'[0m'),
    ('mask_colour_hash_yellow','render','{"pattern":"{:mask:[Yellow]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[33m2'||char(27)||'[0m'),
    ('mask_colour_hash_mixed','render','{"pattern":"{:mask:[mAgEnTa]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[35m2'||char(27)||'[0m'),
    ('mask_colour_hash_nonmember','error','{"pattern":"{:mask:[Redd]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Native datetime presentation names occupy every slot in the module-owned minimal perfect hash.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('timeseries_inline','render','{"pattern":"{series}","args":[{"name":"series","type":"timeseries","values":["1","2","3"]}]}','1; 2; 3'),
    ('timeseries_explicit_inline','render','{"pattern":"{:inline}","args":[{"type":"timeseries","values":["1","2","3"]}]}','1; 2; 3'),
    ('timeseries_pretty','render','{"pattern":"{:pretty}","args":[{"type":"timeseries","values":["1","2","3"]}]}','1
2
3
'),
    ('timeseries_csv','render','{"pattern":"{:csv}","args":[{"type":"timeseries","values":["1","2","3"]}]}','date,value
,1
,2
,3
'),
    ('timeseries_empty','render','{"pattern":"{}","args":[{"type":"timeseries","values":[]}]}',''),
    ('timeseries_empty_csv','render','{"pattern":"{:csv}","args":[{"type":"timeseries","values":[]}]}','date,value
'),
    ('timeseries_unknown','error','{"pattern":"{:unknown}","args":[{"type":"timeseries","values":["1"]}]}','type'),
    ('timeseries_short_name','error','{"pattern":"{:p}","args":[{"type":"timeseries","values":["1"]}]}','type'),
    ('timeseries_precision','error','{"pattern":"{:.2pretty}","args":[{"type":"timeseries","values":["1"]}]}','type')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('native_name_case_upper','render','{"pattern":"{dt:[upper]dddd do MMMM yyyy}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','WEDNESDAY 10TH JUNE 2026'),
    ('native_name_case_lower','render','{"pattern":"{dt:[lower]ddd MMM yyyy}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','wed jun 2026'),
    ('native_name_case_reset','render','{"pattern":"{dt:[upper]ddd [title]do MMMM yyyy}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','WED 10th June 2026'),
    ('native_name_case_literals','render','{"pattern":"{dt:[lower]dddd \"LITERAL\" [upper]MMMM}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','wednesday LITERAL JUNE'),
    ('native_name_case_upper_first','render','{"pattern":"{dt:[UPPER]do [lower]MMMM}","args":[{"name":"dt","type":"datetime","value":"2026-04-01T00:00:00"}]}','1ST april'),
    ('native_name_case_raised','render','{"pattern":"{dt:[upper]do^ MMMM}","args":[{"name":"dt","type":"datetime","value":"2026-04-01T00:00:00"}]}','1ˢᵗ APRIL'),
    ('native_name_case_long','render','{"pattern":"{dt:[upper][$-F800]}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T00:00:00"}]}','WEDNESDAY, JUNE 10, 2026'),
    ('native_name_case_unknown','error','{"pattern":"{dt:[lowercase]dddd}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T00:00:00"}]}','syntax'),
    ('native_name_case_mask_rejected','error','{"pattern":"{dt:mask:[upper]dddd}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T00:00:00"}]}','syntax'),
    ('native_name_case_numeric_rejected','error','{"pattern":"{dt:[upper]0.00}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T00:00:00"}]}','syntax'),
    ('native_omitted_seconds_date','render','{"pattern":"{dt:yyyy-MM-dd}","args":[{"name":"dt","type":"datetime","value":"2026-12-31T23:59:59.875"}]}','2026-12-31'),
    ('native_omitted_seconds_minutes','render','{"pattern":"{dt:yyyy-MM-dd hh:mm}","args":[{"name":"dt","type":"datetime","value":"2026-12-31T23:59:59.875"}]}','2026-12-31 23:59'),
    ('native_omitted_seconds_period','render','{"pattern":"{dt:h:mmam/pm}","args":[{"name":"dt","type":"datetime","value":"2026-12-31T23:59:59.875"}]}','11:59pm'),
    ('native_displayed_seconds_round','render','{"pattern":"{dt:yyyy-MM-dd hh:mm:ss}","args":[{"name":"dt","type":"datetime","value":"2026-12-31T23:59:59.875"}]}','2027-01-01 00:00:00'),
    ('native_iso_whole_seconds','render','{"pattern":"{dt:iso}","args":[{"name":"dt","type":"datetime","value":"2026-12-31T23:59:59.875"}]}','2026-12-31T23:59:59'),
    ('native_time_whole_seconds','render','{"pattern":"{dt:time}","args":[{"name":"dt","type":"datetime","value":"2026-12-31T23:59:59.875"}]}','23:59:59'),
    ('native_iso_early_year','render','{"pattern":"{dt:iso}","args":[{"name":"dt","type":"datetime","value":"1-01-01T00:00:00"}]}','0001-01-01T00:00:00'),
    ('native_iso_wide_year','render','{"pattern":"{dt:iso}","args":[{"name":"dt","type":"datetime","value":"12026-06-10T13:05:06"}]}','12026-06-10T13:05:06'),
    ('native_datetime_invalid_seconds','error','{"pattern":"{dt:iso}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:nan"}]}','argument'),
    ('native_datetime_invalid_month','error','{"pattern":"{dt:date}","args":[{"name":"dt","type":"datetime","value":"2026-13-10T00:00:00"}]}','argument'),
    ('native_datetime_invalid_hour','error','{"pattern":"{dt:time}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T24:05:06"}]}','argument')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('lingua_default','render','{"pattern":"{dt}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','10 juin 2026'),
    ('lingua_explicit_default','render','{"pattern":"{dt:lingua}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','10 juin 2026'),
    ('lingua_french','render','{"pattern":"{dt:fr_FR}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','10 juin 2026'),
    ('lingua_french_first','render','{"pattern":"{dt:fr_FR}","args":[{"name":"dt","type":"datetime","value":"2026-06-01T00:00:00"}]}','1ᵉʳ juin 2026'),
    ('lingua_spanish','render','{"pattern":"{dt:es_ES}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','10 de junio de 2026'),
    ('lingua_welsh','render','{"pattern":"{dt:cy_GB}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','10 Mehefin 2026'),
    ('lingua_greek','render','{"pattern":"{dt:el_GR}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','10 Ιουνίου 2026'),
    ('lingua_russian','render','{"pattern":"{dt:ru_RU}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','10 июня 2026 г.'),
    ('lingua_japanese','render','{"pattern":"{dt:ja_JP}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','2026年6月10日'),
    ('lingua_hebrew_new_year','render','{"pattern":"{dt:he_IL}","args":[{"name":"dt","type":"datetime","value":"2024-10-03T00:00:00"}]}','1 בתשרי 5785'),
    ('lingua_hebrew_adar_first','render','{"pattern":"{dt:he_IL}","args":[{"name":"dt","type":"datetime","value":"2024-02-10T00:00:00"}]}','1 באדר א׳ 5784'),
    ('lingua_hebrew_adar_second','render','{"pattern":"{dt:he_IL}","args":[{"name":"dt","type":"datetime","value":"2024-03-11T00:00:00"}]}','1 באדר ב׳ 5784'),
    ('lingua_hebrew_adar_common','render','{"pattern":"{dt:he_IL}","args":[{"name":"dt","type":"datetime","value":"2023-02-22T00:00:00"}]}','1 באדר 5783'),
    ('lingua_arabic_new_year','render','{"pattern":"{dt:ar_SA}","args":[{"name":"dt","type":"datetime","value":"2025-06-27T00:00:00"}]}','١ محرم ١٤٤٧'),
    ('lingua_uk_ordinal','render','{"pattern":"{dt:en_GB}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T00:00:00"}]}','10ᵗʰ June 2026'),
    ('lingua_uk_eleventh','render','{"pattern":"{dt:en_GB}","args":[{"name":"dt","type":"datetime","value":"2026-06-11T00:00:00"}]}','11ᵗʰ June 2026'),
    ('lingua_uk_twenty_first','render','{"pattern":"{dt:en_GB}","args":[{"name":"dt","type":"datetime","value":"2026-06-21T00:00:00"}]}','21ˢᵗ June 2026'),
    ('lingua_unknown_locale','error','{"pattern":"{dt:zz_ZZ}","args":[{"name":"dt","type":"datetime","value":"2026-06-10T13:05:06"}]}','type')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('native_datetime_hash_month','render','{"pattern":"{:M}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','2'),
    ('native_datetime_hash_date','render','{"pattern":"{:date}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','2026-02-10'),
    ('native_datetime_hash_minute','render','{"pattern":"{:m}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','5'),
    ('native_datetime_hash_hour','render','{"pattern":"{:h}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','13'),
    ('native_datetime_hash_second','render','{"pattern":"{:s}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','6'),
    ('native_datetime_hash_day','render','{"pattern":"{:d}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','10'),
    ('native_datetime_hash_datetime','render','{"pattern":"{:datetime}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','2026-02-10T13:05:06'),
    ('native_datetime_hash_iso','render','{"pattern":"{:iso}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','2026-02-10T13:05:06'),
    ('native_datetime_hash_year','render','{"pattern":"{:y}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','26'),
    ('native_datetime_hash_time','render','{"pattern":"{:time}","args":[{"type":"datetime","value":"2026-02-10T13:05:06.125"}]}','13:05:06')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('native_repeated_year_one_field','render','{"pattern":"Chinese New Year {dt:yyyy: yyyy-MM-dd}","args":[{"name":"dt","type":"datetime","value":"2020-01-25T00:00:00"}]}','Chinese New Year 2020: 2020-01-25')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('calendar_christian','render','{"pattern":"{dt:christian}","args":[{"name":"dt","type":"datetime","value":"2026-06-21T00:00:00"}]}','Gregorian 2026-06-21; Julian 2026-06-08'),
    ('calendar_chinese','render','{"pattern":"{dt:chinese}","args":[{"name":"dt","type":"datetime","value":"2026-02-17T00:00:00"}]}','Year 4724 (Horse), month 1, day 1'),
    ('calendar_hindu','render','{"pattern":"{dt:hindu}","args":[{"name":"dt","type":"datetime","value":"2026-06-21T00:00:00"}]}','Vikram Samvat 2083, Ashadha Shukla 7, lunar day 7'),
    ('calendar_buddhist','render','{"pattern":"{dt:buddhist}","args":[{"name":"dt","type":"datetime","value":"2026-06-21T00:00:00"}]}','B.E. 2569-06-21 (Thai solar)'),
    ('calendar_muslim','render','{"pattern":"{dt:muslim}","args":[{"name":"dt","type":"datetime","value":"2026-02-17T00:00:00"}]}','29 Sha''ban 1447 AH'),
    ('calendar_jewish','render','{"pattern":"{dt:jewish}","args":[{"name":"dt","type":"datetime","value":"2024-10-03T00:00:00"}]}','1 Tishrei 5785 AM'),
    ('calendar_cherokee','render','{"pattern":"{dt:cherokee}","args":[{"name":"dt","type":"datetime","value":"2026-06-21T00:00:00"}]}','Cherokee civil Green Corn Moon, day 21, year 2026'),
    ('calendar_mayan','render','{"pattern":"{dt:mayan}","args":[{"name":"dt","type":"datetime","value":"2026-06-21T00:00:00"}]}','Long Count 13.0.13.12.10; Tzolk''in 7 Ok; Haab 3 Sek'),
    ('calendar_aztec','render','{"pattern":"{dt:aztec}","args":[{"name":"dt","type":"datetime","value":"2026-06-21T00:00:00"}]}','Tonalpohualli 5 Mazatl; Xiuhpohualli day 19 of Etzalcualiztli; year 1 Tochtli'),
    ('calendar_ethiopian','render','{"pattern":"{dt:ethiopian}","args":[{"name":"dt","type":"datetime","value":"2023-09-11T00:00:00"}]}','1 Meskerem 2016 EC'),
    ('calendar_unknown_name','error','{"pattern":"{:mayan_extra}","args":[{"type":"datetime","value":"2026-06-21T00:00:00"}]}','type')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Independent named-colour RGB references from W3C CSS Color 4; the eight original names retain ANSI codes.
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_aliceblue','render','{"pattern":"{:mask:[aliceblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;248;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_antiquewhite','render','{"pattern":"{:mask:[antiquewhite]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;250;235;215m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_aqua','render','{"pattern":"{:mask:[aqua]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;255;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_aquamarine','render','{"pattern":"{:mask:[aquamarine]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;127;255;212m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_azure','render','{"pattern":"{:mask:[azure]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;255;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_beige','render','{"pattern":"{:mask:[beige]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;245;245;220m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_bisque','render','{"pattern":"{:mask:[bisque]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;228;196m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_black','render','{"pattern":"{:mask:[black]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[30m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_blanchedalmond','render','{"pattern":"{:mask:[blanchedalmond]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;235;205m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_blue','render','{"pattern":"{:mask:[blue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[34m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_blueviolet','render','{"pattern":"{:mask:[blueviolet]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;138;43;226m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_brown','render','{"pattern":"{:mask:[brown]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;165;42;42m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_burlywood','render','{"pattern":"{:mask:[burlywood]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;222;184;135m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_cadetblue','render','{"pattern":"{:mask:[cadetblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;95;158;160m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_chartreuse','render','{"pattern":"{:mask:[chartreuse]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;127;255;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_chocolate','render','{"pattern":"{:mask:[chocolate]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;210;105;30m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_coral','render','{"pattern":"{:mask:[coral]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;127;80m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_cornflowerblue','render','{"pattern":"{:mask:[cornflowerblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;100;149;237m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_cornsilk','render','{"pattern":"{:mask:[cornsilk]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;248;220m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_crimson','render','{"pattern":"{:mask:[crimson]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;220;20;60m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_cyan','render','{"pattern":"{:mask:[cyan]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[36m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkblue','render','{"pattern":"{:mask:[darkblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;0;139m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkcyan','render','{"pattern":"{:mask:[darkcyan]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;139;139m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkgoldenrod','render','{"pattern":"{:mask:[darkgoldenrod]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;184;134;11m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkgray','render','{"pattern":"{:mask:[darkgray]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;169;169;169m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkgreen','render','{"pattern":"{:mask:[darkgreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;100;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkgrey','render','{"pattern":"{:mask:[darkgrey]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;169;169;169m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkkhaki','render','{"pattern":"{:mask:[darkkhaki]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;189;183;107m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkmagenta','render','{"pattern":"{:mask:[darkmagenta]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;139;0;139m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkolivegreen','render','{"pattern":"{:mask:[darkolivegreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;85;107;47m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkorange','render','{"pattern":"{:mask:[darkorange]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;140;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkorchid','render','{"pattern":"{:mask:[darkorchid]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;153;50;204m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkred','render','{"pattern":"{:mask:[darkred]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;139;0;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darksalmon','render','{"pattern":"{:mask:[darksalmon]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;233;150;122m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkseagreen','render','{"pattern":"{:mask:[darkseagreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;143;188;143m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkslateblue','render','{"pattern":"{:mask:[darkslateblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;72;61;139m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkslategray','render','{"pattern":"{:mask:[darkslategray]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;47;79;79m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkslategrey','render','{"pattern":"{:mask:[darkslategrey]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;47;79;79m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkturquoise','render','{"pattern":"{:mask:[darkturquoise]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;206;209m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_darkviolet','render','{"pattern":"{:mask:[darkviolet]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;148;0;211m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_deeppink','render','{"pattern":"{:mask:[deeppink]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;20;147m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_deepskyblue','render','{"pattern":"{:mask:[deepskyblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;191;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_dimgray','render','{"pattern":"{:mask:[dimgray]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;105;105;105m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_dimgrey','render','{"pattern":"{:mask:[dimgrey]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;105;105;105m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_dodgerblue','render','{"pattern":"{:mask:[dodgerblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;30;144;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_firebrick','render','{"pattern":"{:mask:[firebrick]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;178;34;34m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_floralwhite','render','{"pattern":"{:mask:[floralwhite]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;250;240m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_forestgreen','render','{"pattern":"{:mask:[forestgreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;34;139;34m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_fuchsia','render','{"pattern":"{:mask:[fuchsia]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;0;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_gainsboro','render','{"pattern":"{:mask:[gainsboro]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;220;220;220m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_ghostwhite','render','{"pattern":"{:mask:[ghostwhite]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;248;248;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_gold','render','{"pattern":"{:mask:[gold]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;215;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_goldenrod','render','{"pattern":"{:mask:[goldenrod]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;218;165;32m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_gray','render','{"pattern":"{:mask:[gray]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;128;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_green','render','{"pattern":"{:mask:[green]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[32m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_greenyellow','render','{"pattern":"{:mask:[greenyellow]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;173;255;47m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_grey','render','{"pattern":"{:mask:[grey]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;128;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_honeydew','render','{"pattern":"{:mask:[honeydew]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;255;240m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_hotpink','render','{"pattern":"{:mask:[hotpink]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;105;180m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_indianred','render','{"pattern":"{:mask:[indianred]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;205;92;92m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_indigo','render','{"pattern":"{:mask:[indigo]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;75;0;130m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_ivory','render','{"pattern":"{:mask:[ivory]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;255;240m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_khaki','render','{"pattern":"{:mask:[khaki]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;230;140m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lavender','render','{"pattern":"{:mask:[lavender]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;230;230;250m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lavenderblush','render','{"pattern":"{:mask:[lavenderblush]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;240;245m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lawngreen','render','{"pattern":"{:mask:[lawngreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;124;252;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lemonchiffon','render','{"pattern":"{:mask:[lemonchiffon]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;250;205m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightblue','render','{"pattern":"{:mask:[lightblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;173;216;230m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightcoral','render','{"pattern":"{:mask:[lightcoral]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;128;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightcyan','render','{"pattern":"{:mask:[lightcyan]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;224;255;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightgoldenrodyellow','render','{"pattern":"{:mask:[lightgoldenrodyellow]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;250;250;210m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightgray','render','{"pattern":"{:mask:[lightgray]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;211;211;211m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightgreen','render','{"pattern":"{:mask:[lightgreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;144;238;144m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightgrey','render','{"pattern":"{:mask:[lightgrey]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;211;211;211m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightpink','render','{"pattern":"{:mask:[lightpink]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;182;193m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightsalmon','render','{"pattern":"{:mask:[lightsalmon]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;160;122m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightseagreen','render','{"pattern":"{:mask:[lightseagreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;32;178;170m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightskyblue','render','{"pattern":"{:mask:[lightskyblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;135;206;250m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightslategray','render','{"pattern":"{:mask:[lightslategray]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;119;136;153m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightslategrey','render','{"pattern":"{:mask:[lightslategrey]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;119;136;153m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightsteelblue','render','{"pattern":"{:mask:[lightsteelblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;176;196;222m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lightyellow','render','{"pattern":"{:mask:[lightyellow]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;255;224m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_lime','render','{"pattern":"{:mask:[lime]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;255;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_limegreen','render','{"pattern":"{:mask:[limegreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;50;205;50m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_linen','render','{"pattern":"{:mask:[linen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;250;240;230m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_magenta','render','{"pattern":"{:mask:[magenta]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[35m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_maroon','render','{"pattern":"{:mask:[maroon]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;0;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumaquamarine','render','{"pattern":"{:mask:[mediumaquamarine]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;102;205;170m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumblue','render','{"pattern":"{:mask:[mediumblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;0;205m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumorchid','render','{"pattern":"{:mask:[mediumorchid]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;186;85;211m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumpurple','render','{"pattern":"{:mask:[mediumpurple]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;147;112;219m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumseagreen','render','{"pattern":"{:mask:[mediumseagreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;60;179;113m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumslateblue','render','{"pattern":"{:mask:[mediumslateblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;123;104;238m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumspringgreen','render','{"pattern":"{:mask:[mediumspringgreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;250;154m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumturquoise','render','{"pattern":"{:mask:[mediumturquoise]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;72;209;204m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mediumvioletred','render','{"pattern":"{:mask:[mediumvioletred]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;199;21;133m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_midnightblue','render','{"pattern":"{:mask:[midnightblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;25;25;112m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mintcream','render','{"pattern":"{:mask:[mintcream]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;245;255;250m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_mistyrose','render','{"pattern":"{:mask:[mistyrose]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;228;225m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_moccasin','render','{"pattern":"{:mask:[moccasin]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;228;181m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_navajowhite','render','{"pattern":"{:mask:[navajowhite]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;222;173m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_navy','render','{"pattern":"{:mask:[navy]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;0;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_oldlace','render','{"pattern":"{:mask:[oldlace]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;253;245;230m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_olive','render','{"pattern":"{:mask:[olive]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;128;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_olivedrab','render','{"pattern":"{:mask:[olivedrab]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;107;142;35m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_orange','render','{"pattern":"{:mask:[orange]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;165;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_orangered','render','{"pattern":"{:mask:[orangered]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;69;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_orchid','render','{"pattern":"{:mask:[orchid]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;218;112;214m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_palegoldenrod','render','{"pattern":"{:mask:[palegoldenrod]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;238;232;170m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_palegreen','render','{"pattern":"{:mask:[palegreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;152;251;152m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_paleturquoise','render','{"pattern":"{:mask:[paleturquoise]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;175;238;238m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_palevioletred','render','{"pattern":"{:mask:[palevioletred]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;219;112;147m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_papayawhip','render','{"pattern":"{:mask:[papayawhip]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;239;213m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_peachpuff','render','{"pattern":"{:mask:[peachpuff]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;218;185m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_peru','render','{"pattern":"{:mask:[peru]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;205;133;63m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_pink','render','{"pattern":"{:mask:[pink]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;192;203m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_plum','render','{"pattern":"{:mask:[plum]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;221;160;221m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_powderblue','render','{"pattern":"{:mask:[powderblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;176;224;230m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_purple','render','{"pattern":"{:mask:[purple]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;0;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_rebeccapurple','render','{"pattern":"{:mask:[rebeccapurple]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;102;51;153m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_red','render','{"pattern":"{:mask:[red]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[31m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_rosybrown','render','{"pattern":"{:mask:[rosybrown]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;188;143;143m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_royalblue','render','{"pattern":"{:mask:[royalblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;65;105;225m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_saddlebrown','render','{"pattern":"{:mask:[saddlebrown]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;139;69;19m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_salmon','render','{"pattern":"{:mask:[salmon]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;250;128;114m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_sandybrown','render','{"pattern":"{:mask:[sandybrown]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;244;164;96m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_seagreen','render','{"pattern":"{:mask:[seagreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;46;139;87m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_seashell','render','{"pattern":"{:mask:[seashell]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;245;238m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_sienna','render','{"pattern":"{:mask:[sienna]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;160;82;45m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_silver','render','{"pattern":"{:mask:[silver]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;192;192;192m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_skyblue','render','{"pattern":"{:mask:[skyblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;135;206;235m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_slateblue','render','{"pattern":"{:mask:[slateblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;106;90;205m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_slategray','render','{"pattern":"{:mask:[slategray]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;112;128;144m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_slategrey','render','{"pattern":"{:mask:[slategrey]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;112;128;144m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_snow','render','{"pattern":"{:mask:[snow]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;250;250m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_springgreen','render','{"pattern":"{:mask:[springgreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;255;127m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_steelblue','render','{"pattern":"{:mask:[steelblue]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;70;130;180m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_tan','render','{"pattern":"{:mask:[tan]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;210;180;140m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_teal','render','{"pattern":"{:mask:[teal]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;128;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_thistle','render','{"pattern":"{:mask:[thistle]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;216;191;216m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_tomato','render','{"pattern":"{:mask:[tomato]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;99;71m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_turquoise','render','{"pattern":"{:mask:[turquoise]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;64;224;208m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_violet','render','{"pattern":"{:mask:[violet]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;238;130;238m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_wheat','render','{"pattern":"{:mask:[wheat]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;245;222;179m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_white','render','{"pattern":"{:mask:[white]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[37m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_whitesmoke','render','{"pattern":"{:mask:[whitesmoke]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;245;245;245m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_yellow','render','{"pattern":"{:mask:[yellow]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[33m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_yellowgreen','render','{"pattern":"{:mask:[yellowgreen]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;154;205;50m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_peach','render','{"pattern":"{:mask:[Peach]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;204;153m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Case-insensitive native codes and checked non-members for every colour dictionary slot.
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_aliceblue','render','{"pattern":"{:[ALICEBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;248;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_aliceblue','error','{"pattern":"{:[alicebluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_antiquewhite','render','{"pattern":"{:[ANTIQUEWHITE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;250;235;215m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_antiquewhite','error','{"pattern":"{:[antiquewhitex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_aqua','render','{"pattern":"{:[AQUA]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;255;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_aqua','error','{"pattern":"{:[aquax]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_aquamarine','render','{"pattern":"{:[AQUAMARINE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;127;255;212m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_aquamarine','error','{"pattern":"{:[aquamarinex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_azure','render','{"pattern":"{:[AZURE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;255;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_azure','error','{"pattern":"{:[azurex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_beige','render','{"pattern":"{:[BEIGE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;245;245;220m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_beige','error','{"pattern":"{:[beigex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_bisque','render','{"pattern":"{:[BISQUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;228;196m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_bisque','error','{"pattern":"{:[bisquex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_black','render','{"pattern":"{:[BLACK]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[30m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_black','error','{"pattern":"{:[blackx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_blanchedalmond','render','{"pattern":"{:[BLANCHEDALMOND]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;235;205m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_blanchedalmond','error','{"pattern":"{:[blanchedalmondx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_blue','render','{"pattern":"{:[BLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[34m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_blue','error','{"pattern":"{:[bluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_blueviolet','render','{"pattern":"{:[BLUEVIOLET]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;138;43;226m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_blueviolet','error','{"pattern":"{:[bluevioletx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_brown','render','{"pattern":"{:[BROWN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;165;42;42m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_brown','error','{"pattern":"{:[brownx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_burlywood','render','{"pattern":"{:[BURLYWOOD]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;222;184;135m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_burlywood','error','{"pattern":"{:[burlywoodx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_cadetblue','render','{"pattern":"{:[CADETBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;95;158;160m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_cadetblue','error','{"pattern":"{:[cadetbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_chartreuse','render','{"pattern":"{:[CHARTREUSE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;127;255;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_chartreuse','error','{"pattern":"{:[chartreusex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_chocolate','render','{"pattern":"{:[CHOCOLATE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;210;105;30m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_chocolate','error','{"pattern":"{:[chocolatex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_coral','render','{"pattern":"{:[CORAL]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;127;80m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_coral','error','{"pattern":"{:[coralx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_cornflowerblue','render','{"pattern":"{:[CORNFLOWERBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;100;149;237m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_cornflowerblue','error','{"pattern":"{:[cornflowerbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_cornsilk','render','{"pattern":"{:[CORNSILK]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;248;220m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_cornsilk','error','{"pattern":"{:[cornsilkx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_crimson','render','{"pattern":"{:[CRIMSON]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;220;20;60m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_crimson','error','{"pattern":"{:[crimsonx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_cyan','render','{"pattern":"{:[CYAN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[36m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_cyan','error','{"pattern":"{:[cyanx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkblue','render','{"pattern":"{:[DARKBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;0;139m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkblue','error','{"pattern":"{:[darkbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkcyan','render','{"pattern":"{:[DARKCYAN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;139;139m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkcyan','error','{"pattern":"{:[darkcyanx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkgoldenrod','render','{"pattern":"{:[DARKGOLDENROD]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;184;134;11m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkgoldenrod','error','{"pattern":"{:[darkgoldenrodx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkgray','render','{"pattern":"{:[DARKGRAY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;169;169;169m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkgray','error','{"pattern":"{:[darkgrayx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkgreen','render','{"pattern":"{:[DARKGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;100;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkgreen','error','{"pattern":"{:[darkgreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkgrey','render','{"pattern":"{:[DARKGREY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;169;169;169m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkgrey','error','{"pattern":"{:[darkgreyx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkkhaki','render','{"pattern":"{:[DARKKHAKI]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;189;183;107m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkkhaki','error','{"pattern":"{:[darkkhakix]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkmagenta','render','{"pattern":"{:[DARKMAGENTA]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;139;0;139m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkmagenta','error','{"pattern":"{:[darkmagentax]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkolivegreen','render','{"pattern":"{:[DARKOLIVEGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;85;107;47m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkolivegreen','error','{"pattern":"{:[darkolivegreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkorange','render','{"pattern":"{:[DARKORANGE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;140;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkorange','error','{"pattern":"{:[darkorangex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkorchid','render','{"pattern":"{:[DARKORCHID]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;153;50;204m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkorchid','error','{"pattern":"{:[darkorchidx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkred','render','{"pattern":"{:[DARKRED]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;139;0;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkred','error','{"pattern":"{:[darkredx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darksalmon','render','{"pattern":"{:[DARKSALMON]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;233;150;122m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darksalmon','error','{"pattern":"{:[darksalmonx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkseagreen','render','{"pattern":"{:[DARKSEAGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;143;188;143m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkseagreen','error','{"pattern":"{:[darkseagreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkslateblue','render','{"pattern":"{:[DARKSLATEBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;72;61;139m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkslateblue','error','{"pattern":"{:[darkslatebluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkslategray','render','{"pattern":"{:[DARKSLATEGRAY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;47;79;79m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkslategray','error','{"pattern":"{:[darkslategrayx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkslategrey','render','{"pattern":"{:[DARKSLATEGREY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;47;79;79m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkslategrey','error','{"pattern":"{:[darkslategreyx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkturquoise','render','{"pattern":"{:[DARKTURQUOISE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;206;209m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkturquoise','error','{"pattern":"{:[darkturquoisex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_darkviolet','render','{"pattern":"{:[DARKVIOLET]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;148;0;211m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_darkviolet','error','{"pattern":"{:[darkvioletx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_deeppink','render','{"pattern":"{:[DEEPPINK]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;20;147m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_deeppink','error','{"pattern":"{:[deeppinkx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_deepskyblue','render','{"pattern":"{:[DEEPSKYBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;191;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_deepskyblue','error','{"pattern":"{:[deepskybluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_dimgray','render','{"pattern":"{:[DIMGRAY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;105;105;105m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_dimgray','error','{"pattern":"{:[dimgrayx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_dimgrey','render','{"pattern":"{:[DIMGREY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;105;105;105m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_dimgrey','error','{"pattern":"{:[dimgreyx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_dodgerblue','render','{"pattern":"{:[DODGERBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;30;144;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_dodgerblue','error','{"pattern":"{:[dodgerbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_firebrick','render','{"pattern":"{:[FIREBRICK]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;178;34;34m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_firebrick','error','{"pattern":"{:[firebrickx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_floralwhite','render','{"pattern":"{:[FLORALWHITE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;250;240m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_floralwhite','error','{"pattern":"{:[floralwhitex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_forestgreen','render','{"pattern":"{:[FORESTGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;34;139;34m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_forestgreen','error','{"pattern":"{:[forestgreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_fuchsia','render','{"pattern":"{:[FUCHSIA]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;0;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_fuchsia','error','{"pattern":"{:[fuchsiax]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_gainsboro','render','{"pattern":"{:[GAINSBORO]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;220;220;220m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_gainsboro','error','{"pattern":"{:[gainsborox]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_ghostwhite','render','{"pattern":"{:[GHOSTWHITE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;248;248;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_ghostwhite','error','{"pattern":"{:[ghostwhitex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_gold','render','{"pattern":"{:[GOLD]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;215;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_gold','error','{"pattern":"{:[goldx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_goldenrod','render','{"pattern":"{:[GOLDENROD]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;218;165;32m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_goldenrod','error','{"pattern":"{:[goldenrodx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_gray','render','{"pattern":"{:[GRAY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;128;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_gray','error','{"pattern":"{:[grayx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_green','render','{"pattern":"{:[GREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[32m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_green','error','{"pattern":"{:[greenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_greenyellow','render','{"pattern":"{:[GREENYELLOW]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;173;255;47m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_greenyellow','error','{"pattern":"{:[greenyellowx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_grey','render','{"pattern":"{:[GREY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;128;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_grey','error','{"pattern":"{:[greyx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_honeydew','render','{"pattern":"{:[HONEYDEW]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;255;240m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_honeydew','error','{"pattern":"{:[honeydewx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_hotpink','render','{"pattern":"{:[HOTPINK]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;105;180m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_hotpink','error','{"pattern":"{:[hotpinkx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_indianred','render','{"pattern":"{:[INDIANRED]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;205;92;92m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_indianred','error','{"pattern":"{:[indianredx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_indigo','render','{"pattern":"{:[INDIGO]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;75;0;130m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_indigo','error','{"pattern":"{:[indigox]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_ivory','render','{"pattern":"{:[IVORY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;255;240m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_ivory','error','{"pattern":"{:[ivoryx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_khaki','render','{"pattern":"{:[KHAKI]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;230;140m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_khaki','error','{"pattern":"{:[khakix]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lavender','render','{"pattern":"{:[LAVENDER]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;230;230;250m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lavender','error','{"pattern":"{:[lavenderx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lavenderblush','render','{"pattern":"{:[LAVENDERBLUSH]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;240;245m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lavenderblush','error','{"pattern":"{:[lavenderblushx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lawngreen','render','{"pattern":"{:[LAWNGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;124;252;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lawngreen','error','{"pattern":"{:[lawngreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lemonchiffon','render','{"pattern":"{:[LEMONCHIFFON]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;250;205m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lemonchiffon','error','{"pattern":"{:[lemonchiffonx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightblue','render','{"pattern":"{:[LIGHTBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;173;216;230m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightblue','error','{"pattern":"{:[lightbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightcoral','render','{"pattern":"{:[LIGHTCORAL]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;240;128;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightcoral','error','{"pattern":"{:[lightcoralx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightcyan','render','{"pattern":"{:[LIGHTCYAN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;224;255;255m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightcyan','error','{"pattern":"{:[lightcyanx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightgoldenrodyellow','render','{"pattern":"{:[LIGHTGOLDENRODYELLOW]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;250;250;210m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightgoldenrodyellow','error','{"pattern":"{:[lightgoldenrodyellowx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightgray','render','{"pattern":"{:[LIGHTGRAY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;211;211;211m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightgray','error','{"pattern":"{:[lightgrayx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightgreen','render','{"pattern":"{:[LIGHTGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;144;238;144m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightgreen','error','{"pattern":"{:[lightgreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightgrey','render','{"pattern":"{:[LIGHTGREY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;211;211;211m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightgrey','error','{"pattern":"{:[lightgreyx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightpink','render','{"pattern":"{:[LIGHTPINK]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;182;193m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightpink','error','{"pattern":"{:[lightpinkx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightsalmon','render','{"pattern":"{:[LIGHTSALMON]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;160;122m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightsalmon','error','{"pattern":"{:[lightsalmonx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightseagreen','render','{"pattern":"{:[LIGHTSEAGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;32;178;170m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightseagreen','error','{"pattern":"{:[lightseagreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightskyblue','render','{"pattern":"{:[LIGHTSKYBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;135;206;250m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightskyblue','error','{"pattern":"{:[lightskybluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightslategray','render','{"pattern":"{:[LIGHTSLATEGRAY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;119;136;153m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightslategray','error','{"pattern":"{:[lightslategrayx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightslategrey','render','{"pattern":"{:[LIGHTSLATEGREY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;119;136;153m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightslategrey','error','{"pattern":"{:[lightslategreyx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightsteelblue','render','{"pattern":"{:[LIGHTSTEELBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;176;196;222m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightsteelblue','error','{"pattern":"{:[lightsteelbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lightyellow','render','{"pattern":"{:[LIGHTYELLOW]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;255;224m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lightyellow','error','{"pattern":"{:[lightyellowx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_lime','render','{"pattern":"{:[LIME]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;255;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_lime','error','{"pattern":"{:[limex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_limegreen','render','{"pattern":"{:[LIMEGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;50;205;50m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_limegreen','error','{"pattern":"{:[limegreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_linen','render','{"pattern":"{:[LINEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;250;240;230m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_linen','error','{"pattern":"{:[linenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_magenta','render','{"pattern":"{:[MAGENTA]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[35m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_magenta','error','{"pattern":"{:[magentax]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_maroon','render','{"pattern":"{:[MAROON]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;0;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_maroon','error','{"pattern":"{:[maroonx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumaquamarine','render','{"pattern":"{:[MEDIUMAQUAMARINE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;102;205;170m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumaquamarine','error','{"pattern":"{:[mediumaquamarinex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumblue','render','{"pattern":"{:[MEDIUMBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;0;205m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumblue','error','{"pattern":"{:[mediumbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumorchid','render','{"pattern":"{:[MEDIUMORCHID]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;186;85;211m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumorchid','error','{"pattern":"{:[mediumorchidx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumpurple','render','{"pattern":"{:[MEDIUMPURPLE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;147;112;219m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumpurple','error','{"pattern":"{:[mediumpurplex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumseagreen','render','{"pattern":"{:[MEDIUMSEAGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;60;179;113m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumseagreen','error','{"pattern":"{:[mediumseagreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumslateblue','render','{"pattern":"{:[MEDIUMSLATEBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;123;104;238m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumslateblue','error','{"pattern":"{:[mediumslatebluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumspringgreen','render','{"pattern":"{:[MEDIUMSPRINGGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;250;154m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumspringgreen','error','{"pattern":"{:[mediumspringgreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumturquoise','render','{"pattern":"{:[MEDIUMTURQUOISE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;72;209;204m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumturquoise','error','{"pattern":"{:[mediumturquoisex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mediumvioletred','render','{"pattern":"{:[MEDIUMVIOLETRED]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;199;21;133m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mediumvioletred','error','{"pattern":"{:[mediumvioletredx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_midnightblue','render','{"pattern":"{:[MIDNIGHTBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;25;25;112m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_midnightblue','error','{"pattern":"{:[midnightbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mintcream','render','{"pattern":"{:[MINTCREAM]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;245;255;250m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mintcream','error','{"pattern":"{:[mintcreamx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_mistyrose','render','{"pattern":"{:[MISTYROSE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;228;225m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_mistyrose','error','{"pattern":"{:[mistyrosex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_moccasin','render','{"pattern":"{:[MOCCASIN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;228;181m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_moccasin','error','{"pattern":"{:[moccasinx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_navajowhite','render','{"pattern":"{:[NAVAJOWHITE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;222;173m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_navajowhite','error','{"pattern":"{:[navajowhitex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_navy','render','{"pattern":"{:[NAVY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;0;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_navy','error','{"pattern":"{:[navyx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_oldlace','render','{"pattern":"{:[OLDLACE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;253;245;230m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_oldlace','error','{"pattern":"{:[oldlacex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_olive','render','{"pattern":"{:[OLIVE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;128;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_olive','error','{"pattern":"{:[olivex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_olivedrab','render','{"pattern":"{:[OLIVEDRAB]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;107;142;35m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_olivedrab','error','{"pattern":"{:[olivedrabx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_orange','render','{"pattern":"{:[ORANGE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;165;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_orange','error','{"pattern":"{:[orangex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_orangered','render','{"pattern":"{:[ORANGERED]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;69;0m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_orangered','error','{"pattern":"{:[orangeredx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_orchid','render','{"pattern":"{:[ORCHID]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;218;112;214m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_orchid','error','{"pattern":"{:[orchidx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_palegoldenrod','render','{"pattern":"{:[PALEGOLDENROD]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;238;232;170m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_palegoldenrod','error','{"pattern":"{:[palegoldenrodx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_palegreen','render','{"pattern":"{:[PALEGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;152;251;152m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_palegreen','error','{"pattern":"{:[palegreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_paleturquoise','render','{"pattern":"{:[PALETURQUOISE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;175;238;238m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_paleturquoise','error','{"pattern":"{:[paleturquoisex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_palevioletred','render','{"pattern":"{:[PALEVIOLETRED]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;219;112;147m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_palevioletred','error','{"pattern":"{:[palevioletredx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_papayawhip','render','{"pattern":"{:[PAPAYAWHIP]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;239;213m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_papayawhip','error','{"pattern":"{:[papayawhipx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_peachpuff','render','{"pattern":"{:[PEACHPUFF]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;218;185m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_peachpuff','error','{"pattern":"{:[peachpuffx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_peru','render','{"pattern":"{:[PERU]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;205;133;63m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_peru','error','{"pattern":"{:[perux]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_pink','render','{"pattern":"{:[PINK]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;192;203m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_pink','error','{"pattern":"{:[pinkx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_plum','render','{"pattern":"{:[PLUM]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;221;160;221m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_plum','error','{"pattern":"{:[plumx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_powderblue','render','{"pattern":"{:[POWDERBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;176;224;230m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_powderblue','error','{"pattern":"{:[powderbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_purple','render','{"pattern":"{:[PURPLE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;128;0;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_purple','error','{"pattern":"{:[purplex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_rebeccapurple','render','{"pattern":"{:[REBECCAPURPLE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;102;51;153m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_rebeccapurple','error','{"pattern":"{:[rebeccapurplex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_red','render','{"pattern":"{:[RED]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[31m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_red','error','{"pattern":"{:[redx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_rosybrown','render','{"pattern":"{:[ROSYBROWN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;188;143;143m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_rosybrown','error','{"pattern":"{:[rosybrownx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_royalblue','render','{"pattern":"{:[ROYALBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;65;105;225m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_royalblue','error','{"pattern":"{:[royalbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_saddlebrown','render','{"pattern":"{:[SADDLEBROWN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;139;69;19m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_saddlebrown','error','{"pattern":"{:[saddlebrownx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_salmon','render','{"pattern":"{:[SALMON]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;250;128;114m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_salmon','error','{"pattern":"{:[salmonx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_sandybrown','render','{"pattern":"{:[SANDYBROWN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;244;164;96m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_sandybrown','error','{"pattern":"{:[sandybrownx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_seagreen','render','{"pattern":"{:[SEAGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;46;139;87m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_seagreen','error','{"pattern":"{:[seagreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_seashell','render','{"pattern":"{:[SEASHELL]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;245;238m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_seashell','error','{"pattern":"{:[seashellx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_sienna','render','{"pattern":"{:[SIENNA]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;160;82;45m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_sienna','error','{"pattern":"{:[siennax]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_silver','render','{"pattern":"{:[SILVER]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;192;192;192m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_silver','error','{"pattern":"{:[silverx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_skyblue','render','{"pattern":"{:[SKYBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;135;206;235m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_skyblue','error','{"pattern":"{:[skybluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_slateblue','render','{"pattern":"{:[SLATEBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;106;90;205m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_slateblue','error','{"pattern":"{:[slatebluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_slategray','render','{"pattern":"{:[SLATEGRAY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;112;128;144m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_slategray','error','{"pattern":"{:[slategrayx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_slategrey','render','{"pattern":"{:[SLATEGREY]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;112;128;144m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_slategrey','error','{"pattern":"{:[slategreyx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_snow','render','{"pattern":"{:[SNOW]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;250;250m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_snow','error','{"pattern":"{:[snowx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_springgreen','render','{"pattern":"{:[SPRINGGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;255;127m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_springgreen','error','{"pattern":"{:[springgreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_steelblue','render','{"pattern":"{:[STEELBLUE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;70;130;180m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_steelblue','error','{"pattern":"{:[steelbluex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_tan','render','{"pattern":"{:[TAN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;210;180;140m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_tan','error','{"pattern":"{:[tanx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_teal','render','{"pattern":"{:[TEAL]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;0;128;128m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_teal','error','{"pattern":"{:[tealx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_thistle','render','{"pattern":"{:[THISTLE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;216;191;216m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_thistle','error','{"pattern":"{:[thistlex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_tomato','render','{"pattern":"{:[TOMATO]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;99;71m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_tomato','error','{"pattern":"{:[tomatox]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_turquoise','render','{"pattern":"{:[TURQUOISE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;64;224;208m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_turquoise','error','{"pattern":"{:[turquoisex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_violet','render','{"pattern":"{:[VIOLET]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;238;130;238m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_violet','error','{"pattern":"{:[violetx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_wheat','render','{"pattern":"{:[WHEAT]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;245;222;179m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_wheat','error','{"pattern":"{:[wheatx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_white','render','{"pattern":"{:[WHITE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[37m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_white','error','{"pattern":"{:[whitex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_whitesmoke','render','{"pattern":"{:[WHITESMOKE]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;245;245;245m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_whitesmoke','error','{"pattern":"{:[whitesmokex]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_yellow','render','{"pattern":"{:[YELLOW]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[33m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_yellow','error','{"pattern":"{:[yellowx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_yellowgreen','render','{"pattern":"{:[YELLOWGREEN]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;154;205;50m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_yellowgreen','error','{"pattern":"{:[yellowgreenx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_upper_peach','render','{"pattern":"{:[PEACH]0}","args":[{"type":"int","value":"2"}]}',char(27)||'[38;2;255;204;153m2'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO format_cases(name,operation,input,expected) VALUES ('named_colour_nonmember_peach','error','{"pattern":"{:[peachx]0}","args":[{"type":"int","value":"2"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('named_colour_text','render','{"pattern":"{:0;0;0;[Peach]@}","args":[{"type":"string","value":"Ada"}]}',char(27)||'[38;2;255;204;153mAda'||char(27)||'[0m'),
    ('named_colour_date','render','{"pattern":"{:[Gold]yyyy-MM-dd}","args":[{"type":"datetime","value":"2026-06-10T00:00:00"}]}',char(27)||'[38;2;255;215;0m2026-06-10'||char(27)||'[0m'),
    ('named_colour_alignment','render','{"pattern":"{:>10:[Grey]0.00}","args":[{"type":"double","value":"1.25"}]}','      '||char(27)||'[38;2;128;128;128m1.25'||char(27)||'[0m'),
    ('named_colour_sections','render','{"pattern":"{p:[Gold]+0.00;[Orange](0.00);[Grey]\"zero\"}|{n:[Gold]+0.00;[Orange](0.00);[Grey]\"zero\"}|{z:[Gold]+0.00;[Orange](0.00);[Grey]\"zero\"}","args":[{"name":"p","type":"double","value":"1.25"},{"name":"n","type":"double","value":"-2.5"},{"name":"z","type":"double","value":"-0.0"}]}',char(27)||'[38;2;255;215;0m+1.25'||char(27)||'[0m|'||char(27)||'[38;2;255;165;0m(2.50)'||char(27)||'[0m|'||char(27)||'[38;2;128;128;128mzero'||char(27)||'[0m')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
-- Integration cases for compact runs with colours, sections, Unicode names and retained low components.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('run_global_colour_section','render','{"global_digits":"6","pattern":"{value:[Red]# ##0.0#(*);[Blue](# ##0.0#(*));\"zero\"}","args":[{"name":"value","type":"number","value":"-123456789/10000"}]}',char(27)||'[34m(12 345.7)'||char(27)||'[0m'),
    ('run_global_qfloat_low_component','render','{"global_digits":"32","pattern":"{:0.0#(*)}","args":[{"type":"qfloat","hi":"1","lo":"0x1p-60"}]}','1.0000000000000000008673617379884'),
    ('run_named_unicode','render','{"pattern":"{value:0.0#(ψηφία)}","args":[{"name":"value","type":"number","value":"1/7"},{"name":"ψηφία","type":"int","value":"2"}]}','0.143'),
    ('run_quoted_parentheses','render','{"pattern":"{:0.00\"(49)\"}","args":[{"type":"double","value":"1.25"}]}','1.25(49)'),
    ('run_error_unused_negative_double','error','{"pattern":"{value:0.00;0.0#(x);\"zero\"}","args":[{"name":"value","type":"double","value":"1.25"},{"name":"x","type":"int","value":"-1"}]}','range'),
    ('run_error_unused_negative_number','error','{"pattern":"{value:0.00;0.0#(x);\"zero\"}","args":[{"name":"value","type":"number","value":"5/4"},{"name":"x","type":"int","value":"-1"}]}','range'),
    ('run_error_bool_count','error','{"pattern":"{value:0.0#(x)}","args":[{"name":"value","type":"double","value":"1.25"},{"name":"x","type":"bool","value":true}]}','type'),
    ('run_error_detached_exponent','error','{"pattern":"{:0.0E+00 #(*)}","args":[{"type":"double","value":"1.25"}]}','syntax')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Named monetary/percentage presentations preserve native coefficients and use offline jurisdiction policy.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('percent_named_default','render','{"pattern":"{:percent}","args":[{"type":"double","value":"0.125"}]}','12.50%'),
    ('percent_named_precision','render','{"pattern":"{:.1percent}","args":[{"type":"double","value":"0.125"}]}','12.5%'),
    ('percent_named_integer','render','{"pattern":"{:.0percent}","args":[{"type":"int","value":"2"}]}','200%'),
    ('percent_named_negative','render','{"pattern":"{:percent}","args":[{"type":"double","value":"-0.125"}]}','-12.50%'),
    ('percent_named_positive_zero','render','{"pattern":"{:+percent}","args":[{"type":"double","value":"0"}]}','+0.00%'),
    ('percent_named_negative_zero','render','{"pattern":"{:percent}","args":[{"type":"double","value":"-0"}]}','-0.00%'),
    ('percent_named_exact','render','{"pattern":"{:.25percent}","args":[{"type":"number","value":"1/8"}]}','12.5000000000000000000000000%'),
    ('percent_named_qfloat','render','{"pattern":"{:.4percent}","args":[{"type":"qfloat","value":"0.125"}]}','12.5000%'),
    ('percent_named_complex_real','render','{"pattern":"{:.1percent}","args":[{"type":"complex","value":"0.125"}]}','12.5%'),
    ('percent_named_pad','render','{"pattern":"|{:>10.1percent}|","args":[{"type":"double","value":"0.125"}]}','|     12.5%|'),
    ('percent_named_colour','render','{"pattern":"{:[Green].1percent}","args":[{"type":"double","value":"0.125"}]}',char(27)||'[32m12.5%'||char(27)||'[0m'),
    ('currency_named_default','render','{"pattern":"{:currency}","args":[{"type":"double","value":"1234.5"}]}','£1,234.50'),
    ('currency_named_gb','render','{"pattern":"{:currency_GB}","args":[{"type":"double","value":"1234.5"}]}','£1,234.50'),
    ('currency_named_subdivision','render','{"pattern":"{:currency_GB_ENG}","args":[{"type":"double","value":"1234.5"}]}','£1,234.50'),
    ('currency_named_us','render','{"pattern":"{:currency_US}","args":[{"type":"double","value":"1234.5"}]}','$1,234.50'),
    ('currency_named_fr','render','{"pattern":"{:currency_FR}","args":[{"type":"double","value":"1234.5"}]}','1 234,50 €'),
    ('currency_named_de','render','{"pattern":"{:currency_DE}","args":[{"type":"double","value":"1234.5"}]}','1.234,50 €'),
    ('currency_named_gr','render','{"pattern":"{:currency_GR}","args":[{"type":"double","value":"1234.5"}]}','1.234,50 €'),
    ('currency_named_jp','render','{"pattern":"{:currency_JP}","args":[{"type":"double","value":"1234.5"}]}','￥1,235'),
    ('currency_named_in','render','{"pattern":"{:currency_IN}","args":[{"type":"double","value":"1234567.5"}]}','₹12,34,567.50'),
    ('currency_named_ca_qc','render','{"pattern":"{:currency_CA_QC}","args":[{"type":"double","value":"1234.5"}]}','1 234,50 $'),
    ('currency_named_fraction_places','render','{"pattern":"{:.4currency_GB}","args":[{"type":"number","value":"1/8"}]}','£0.1250'),
    ('currency_named_integer','render','{"pattern":"{:currency_GB}","args":[{"type":"int","value":"1234"}]}','£1,234.00'),
    ('currency_named_qfloat','render','{"pattern":"{:.3currency_GB}","args":[{"type":"qfloat","value":"1.25"}]}','£1.250'),
    ('currency_named_big_integer','render','{"pattern":"{:currency_GB}","args":[{"type":"number","value":"123456789012345678901234567890"}]}','£123,456,789,012,345,678,901,234,567,890.00'),
    ('currency_named_negative','render','{"pattern":"{:currency_GB}","args":[{"type":"double","value":"-1234.5"}]}','-£1,234.50'),
    ('currency_named_negative_zero','render','{"pattern":"{:currency_GB}","args":[{"type":"double","value":"-0"}]}','-£0.00'),
    ('currency_named_plus','render','{"pattern":"{:+currency_GB}","args":[{"type":"double","value":"1234.5"}]}','+£1,234.50'),
    ('currency_named_precision_zero','render','{"pattern":"{:.0currency_GB}","args":[{"type":"double","value":"1234.5"}]}','£1,235'),
    ('currency_named_width','render','{"pattern":"|{:>12currency_GB}|","args":[{"type":"double","value":"1234.5"}]}','|   £1,234.50|'),
    ('currency_named_colour','render','{"pattern":"{:[Gold]currency_GB}","args":[{"type":"double","value":"1234.5"}]}',char(27)||'[38;2;255;215;0m£1,234.50'||char(27)||'[0m'),
    ('percent_named_text_error','error','{"pattern":"{:percent}","args":[{"type":"text","value":"0.125"}]}','type'),
    ('percent_named_date_error','error','{"pattern":"{:percent}","args":[{"type":"datetime","value":"2026-06-10"}]}','type'),
    ('percent_named_complex_error','error','{"pattern":"{:percent}","args":[{"type":"complex","value":"1+2i"}]}','type'),
    ('percent_named_zero_fill_error','error','{"pattern":"{:010percent}","args":[{"type":"double","value":"0.125"}]}','type'),
    ('currency_named_unknown_error','error','{"pattern":"{:currency_ZZ}","args":[{"type":"double","value":"1"}]}','type'),
    ('currency_named_missing_country_error','error','{"pattern":"{:currency_}","args":[{"type":"double","value":"1"}]}','type'),
    ('currency_named_text_error','error','{"pattern":"{:currency_GB}","args":[{"type":"text","value":"1234"}]}','type'),
    ('currency_named_alternate_error','error','{"pattern":"{:#currency_GB}","args":[{"type":"double","value":"1"}]}','type')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('currency_named_kw','render','{"pattern":"{:currency_KW}","args":[{"type":"double","value":"1234.5"}]}',char(8207)||'1,234.500 د.ك.'||char(8207)),
    ('currency_named_kw_negative','render','{"pattern":"{:currency_KW}","args":[{"type":"double","value":"-1234.5"}]}',char(8207)||'-1,234.500 د.ك.'||char(8207)),
    ('currency_named_ch','render','{"pattern":"{:currency_CH}","args":[{"type":"double","value":"1234.5"}]}','CHF 1''234.50'),
    ('currency_named_ch_negative','render','{"pattern":"{:currency_CH}","args":[{"type":"double","value":"-1234.5"}]}','CHF-1''234.50'),
    ('currency_named_numeric_subdivision','render','{"pattern":"{:.1currency_FR_75}","args":[{"type":"double","value":"1234.5"}]}','1 234,5 €')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Fraction masks use exact GMP convergents, fixed-denominator rounding and section-independent padding.
INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_fraction_pi_three','render','{"pattern":"{:000/000}","args":[{"type":"number","value":"pi","digits":"120"}]}','355/113'),
    ('mask_fraction_pi_four','render','{"pattern":"{:0000/0000}","args":[{"type":"number","value":"pi","digits":"120"}]}','0355/0113'),
    ('mask_fraction_pi_five','render','{"pattern":"{:00000/00000}","args":[{"type":"number","value":"pi","digits":"120"}]}','312689/99532'),
    ('mask_fraction_tiny_round','render','{"pattern":"{:0/0}","args":[{"type":"number","value":"1/100"}]}','0/1'),
    ('mask_fraction_negative_mixed','render','{"pattern":"{:# 0/0}","args":[{"type":"number","value":"-17/6"}]}','-2 5/6'),
    ('mask_fraction_improper_padding','render','{"pattern":"{:0000/0000}","args":[{"type":"number","value":"17/6"}]}','0017/0006'),
    ('mask_fraction_scaled_percent','render','{"pattern":"{:0/0%}","args":[{"type":"number","value":"1/8"}]}','25/2%'),
    ('mask_fraction_fixed_large','render','{"pattern":"{:# 0/100000000000000000000}","args":[{"type":"number","value":"1/8"}]}',' 12500000000000000000/100000000000000000000'),
    ('mask_fraction_fixed_half','render','{"pattern":"{:0/10}","args":[{"type":"number","value":"1/20"}]}','1/10'),
    ('mask_fraction_large_integer','render','{"pattern":"{:0/0}","args":[{"type":"number","value":"123456789012345678901234567890"}]}','123456789012345678901234567890/1'),
    ('mask_fraction_exact_twenty','render','{"pattern":"{:0/#####################}","args":[{"type":"number","value":"1/100000000000000000007"}]}','1/100000000000000000007'),
    ('mask_fraction_exact_large_mixed','render','{"pattern":"{:# 0/#####################}","args":[{"type":"number","value":"200000000000000000015/100000000000000000007"}]}','2 1/100000000000000000007'),
    ('mask_fraction_midpoint_above','render','{"pattern":"{:0/0}","args":[{"type":"number","value":"100000000000000000000000000000000000000000000000000000000000000000000000000000001/1800000000000000000000000000000000000000000000000000000000000000000000000000000000"}]}','1/9'),
    ('mask_fraction_midpoint_below','render','{"pattern":"{:0/0}","args":[{"type":"number","value":"99999999999999999999999999999999999999999999999999999999999999999999999999999999/1800000000000000000000000000000000000000000000000000000000000000000000000000000000"}]}','0/1'),
    ('mask_fraction_midpoint_tie','render','{"pattern":"{:0/0}","args":[{"type":"number","value":"1/18"}]}','0/1'),
    ('mask_fraction_mpfr_boundary_above','render','{"pattern":"{:0/0}","args":[{"type":"number","value":"0.055555555555555555555555555555555555555555555555555555555555555555555555555555556","digits":"120"}]}','1/9'),
    ('mask_fraction_mpfr_boundary_below','render','{"pattern":"{:0/0}","args":[{"type":"number","value":"0.055555555555555555555555555555555555555555555555555555555555555555555555555555555","digits":"120"}]}','0/1'),
    ('mask_fraction_qfloat','render','{"pattern":"{:0/00000000000000000000}","args":[{"type":"qfloat","value":"1.25"}]}','5/00000000000000000004')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO format_cases(name,operation,input,expected) VALUES
    ('mask_fraction_mpfr_forty_places','render','{"pattern":"{:0/#########################################}","args":[{"type":"number","value":"1.0000000000000000000000000000000000000001","digits":"160"}]}','10000000000000000000000000000000000000001/10000000000000000000000000000000000000000'),
    ('mask_fraction_negative_fixed_half','render','{"pattern":"{:0/10}","args":[{"type":"number","value":"-1/20","digits":"160"}]}','-1/10'),
    ('mask_fraction_negative_zero','render','{"pattern":"{:0/0}","args":[{"type":"number","value":"-0.0","digits":"160"}]}','-0/1'),
    ('mask_fraction_exact_condition','render','{"pattern":"{:[>1.0000000000000000000000000000000000000000000000000000000000000000000001]0/0;\"low\"}","args":[{"type":"number","value":"100000000000000000000000000000000000000000000000000000000000000000000000000000001/100000000000000000000000000000000000000000000000000000000000000000000000000000000","digits":"160"}]}','low'),
    ('mask_fraction_zero_literal','error','{"pattern":"{:0/\"0\"}","args":[{"type":"number","value":"1/2"}]}','range'),
    ('mask_fraction_zero_literal_native','error','{"pattern":"{:0/\"0\"}","args":[{"type":"double","value":"0.5"}]}','range')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
