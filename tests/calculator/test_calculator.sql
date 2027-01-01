-- Numeric calculator inputs and independent expectations; executable checking and stateful ownership remain in C.
-- Binary display precision; the controller retains its ordinary additional 32 working bits.
CREATE TABLE IF NOT EXISTS calculator_indexed_zeta_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL CHECK (precision BETWEEN 53 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.indexed_zeta','tools/mars_calc/tests/test_calculator.c',
     'tests.test_calculator_indexed_zeta','calculator_indexed_zeta_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
-- Independent ordinal height: https://numberdb.org/Zeros_of_the_Riemann_zeta_function?entry=1
INSERT INTO calculator_indexed_zeta_cases(name,operation,input,expected,precision) VALUES
    ('index_175_rpn','rpn','=0 =175 zetainvn','0.5+357.9526851016322737551289189827774i',320),
    ('index_175_infix','infix','zetainvn(0,175)','0.5+357.9526851016322737551289189827774i',320),
    ('index_1000_rpn','rpn','=0 =1000 zetainvn','0.5+1419.4224809459956864659890380799166i',320),
    ('index_1000_infix','infix','zetainvn(0,1000)','0.5+1419.4224809459956864659890380799166i',320),
    ('lower_1000_rpn','rpn','=0 =-1000 zetainvn','0.5-1419.4224809459956864659890380799166i',320),
    ('index_10000_rpn','rpn','=0 =10000 zetainvn','0.5+9877.7826540055011427740990706901236i',320),
    ('index_30000_rpn','rpn','=0 =30000 zetainvn','0.5+25755.3482745615095514581871369546838i',320),
    ('index_30000_infix','infix','zetainvn(0,30000)','0.5+25755.3482745615095514581871369546838i',320),
    ('index_500000_rpn','rpn','=0 =500000 zetainvn','0.5+319387.2193092304877637483337216418818i',320),
    ('index_500000_infix','infix','zetainvn(0,500000)','0.5+319387.2193092304877637483337216418818i',320)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

CREATE TABLE IF NOT EXISTS calculator_clipboard_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 116 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.clipboard','tools/mars_calc/tests/test_calculator.c',
     'tests.test_calculator_clipboard','calculator_clipboard_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_clipboard_cases(name,operation,input,expected) VALUES
    ('positive_components','copy','2+3i','2 + 3i'),
    ('negative_imaginary','copy','2-3i','2 - 3i'),
    ('negative_real','copy','-2+3i','-2 + 3i'),
    ('negative_components','copy','-2-3i','-2 - 3i'),
    ('imaginary_only','copy','3i','3i'),
    ('negative_imaginary_only','copy','-3i','-3i'),
    ('imaginary_unit','copy','i','i'),
    ('negative_imaginary_unit','copy','-i','-i'),
    ('unit_coefficient','copy','2+i','2 + i'),
    ('negative_unit_coefficient','copy','2-i','2 - i'),
    ('rational_components','copy','47/11+(2/11)*i','47/11 + 2/11i'),
    ('negative_rational_components','copy','-1/3-(2/7)*i','-1/3 - 2/7i'),
    ('imaginary_fraction','copy','(2/7)*i','2/7i'),
    ('real_fraction','copy','5/6','5/6'),
    ('floating_components','roundtrip','sqrt(2)+sqrt(3)*i',''),
    ('negative_floating_components','roundtrip','sqrt(2)-sqrt(3)*i',''),
    ('scientific_components','roundtrip','1.25e100+2.5e-100i',''),
    ('copied_long_components','roundtrip',
     '1.570796326794896619231321691639751442098584699687552910487472296153908203143104499314017412671058533991074'
     ||'+2.2529606289011891120410840499697327886542019204290951080736974294025117134120016476909317160661990112375619i','')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

CREATE TABLE IF NOT EXISTS calculator_replay_budget_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 448 CHECK (precision BETWEEN 53 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.replay_budget','tools/mars_calc/tests/test_calc_replay.c',
     'tests.run_calc_replay_tests.budget','calculator_replay_budget_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_replay_budget_cases(name,operation,input,expected,precision) VALUES
    ('partition_stack_reduce','rpn','partition(1000000)','4',192),
    ('partition_stack_increase','rpn','partition(1000000)','4',640),
    ('partition_infix_reduce','infix','partition(1000000)','4',192),
    ('partition_infix_increase','infix','partition(1000000)','4',640)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
                               expected=excluded.expected,precision=excluded.precision;

CREATE TABLE IF NOT EXISTS calculator_replay_angle_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 320 CHECK (precision BETWEEN 53 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.replay_angles','tools/mars_calc/tests/test_calc_replay.c',
     'tests.run_calc_replay_tests.angles','calculator_replay_angle_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_replay_angle_cases(name,operation,input,expected) VALUES
    ('sine_pi','exact','sin(pi)','0'),
    ('sine_negative_pi','exact','sin(-pi)','0'),
    ('sine_unicode','exact','sin(π)','0'),
    ('cosine_half_pi','exact','cos(pi/2)','0'),
    ('tangent_pi','exact','tan(pi)','0'),
    ('cotangent_half_pi','exact','cot(pi/2)','0'),
    ('secant_pi','exact','sec(pi)','-1'),
    ('cosecant_half_pi','exact','cosec(pi/2)','1'),
    ('cosine_two_pi','exact','cos(2*pi)','1'),
    ('versine_two_pi','exact','versin(2*pi)','0'),
    ('havercosine_pi','exact','havercos(pi)','0'),
    ('added_halves','exact','sin(pi/2+pi/2)','0'),
    ('exact_decimal_factor','exact','cos(.5*pi)','0'),
    ('divided_factor','exact','sin(3*pi/3)','0'),
    ('cancelled_decimal_offset','rounded','sin((pi+1e-100)-1e-100)','0'),
    ('large_quadrant','exact','sin(1000000000000000000000000*pi)','0'),
    ('tangent_pole','reject','tan(pi/2)','pole'),
    ('cosecant_pole','reject','cosec(pi)','pole'),
    ('tiny_literal','close','sin(1e-100)','1e-100'),
    ('tiny_above_pi','close','sin(pi+1e-100)','-1e-100'),
    ('tiny_below_pi','close','sin(pi-1e-100)','1e-100'),
    ('tiny_above_half_pi','close','cos(pi/2+1e-100)','-1e-100'),
    ('tiny_versine_offset','close','versin(2*pi+1e-100)','5e-201'),
    ('tiny_havercosine_offset','close','havercos(pi+1e-100)','2.5e-201'),
    ('tiny_cotangent_offset','close','cot(pi/2+1e-100)','-1e-100'),
    ('positive_tangent_pole_offset','close','tan(pi/2+1e-100)','-1e100'),
    ('negative_pi_offset','close','sin(-pi+1e-100)','-1e-100'),
    ('ordinary_offset','close','sin(pi+.001)','-sin(.001)'),
    ('literal_near_pi','nonzero','sin(3.1415926535897932384626433832795028841971693993751058209749)','nonzero'),
    ('complex_angle','nonzero','sin(pi+i*1e-100)','nonzero'),
    ('unproved_origin','nonzero','sin(sqrt(2))','nonzero')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO calculator_replay_angle_cases(name,operation,input,expected) VALUES
    ('sin_quadrant_0_offset','close','sin(0*pi/2+.001)','sin(0*pi/2+.001)'),
    ('sin_quadrant_1_offset','close','sin(1*pi/2+.001)','sin(1*pi/2+.001)'),
    ('sin_quadrant_2_offset','close','sin(2*pi/2+.001)','sin(2*pi/2+.001)'),
    ('sin_quadrant_3_offset','close','sin(3*pi/2+.001)','sin(3*pi/2+.001)'),
    ('cos_quadrant_0_offset','close','cos(0*pi/2+.001)','cos(0*pi/2+.001)'),
    ('cos_quadrant_1_offset','close','cos(1*pi/2+.001)','cos(1*pi/2+.001)'),
    ('cos_quadrant_2_offset','close','cos(2*pi/2+.001)','cos(2*pi/2+.001)'),
    ('cos_quadrant_3_offset','close','cos(3*pi/2+.001)','cos(3*pi/2+.001)'),
    ('tan_quadrant_0_offset','close','tan(0*pi/2+.001)','tan(0*pi/2+.001)'),
    ('tan_quadrant_1_offset','close','tan(1*pi/2+.001)','tan(1*pi/2+.001)'),
    ('tan_quadrant_2_offset','close','tan(2*pi/2+.001)','tan(2*pi/2+.001)'),
    ('tan_quadrant_3_offset','close','tan(3*pi/2+.001)','tan(3*pi/2+.001)'),
    ('sec_quadrant_0_offset','close','sec(0*pi/2+.001)','sec(0*pi/2+.001)'),
    ('sec_quadrant_1_offset','close','sec(1*pi/2+.001)','sec(1*pi/2+.001)'),
    ('sec_quadrant_2_offset','close','sec(2*pi/2+.001)','sec(2*pi/2+.001)'),
    ('sec_quadrant_3_offset','close','sec(3*pi/2+.001)','sec(3*pi/2+.001)'),
    ('cosec_quadrant_0_offset','close','cosec(0*pi/2+.001)','cosec(0*pi/2+.001)'),
    ('cosec_quadrant_1_offset','close','cosec(1*pi/2+.001)','cosec(1*pi/2+.001)'),
    ('cosec_quadrant_2_offset','close','cosec(2*pi/2+.001)','cosec(2*pi/2+.001)'),
    ('cosec_quadrant_3_offset','close','cosec(3*pi/2+.001)','cosec(3*pi/2+.001)'),
    ('cot_quadrant_0_offset','close','cot(0*pi/2+.001)','cot(0*pi/2+.001)'),
    ('cot_quadrant_1_offset','close','cot(1*pi/2+.001)','cot(1*pi/2+.001)'),
    ('cot_quadrant_2_offset','close','cot(2*pi/2+.001)','cot(2*pi/2+.001)'),
    ('cot_quadrant_3_offset','close','cot(3*pi/2+.001)','cot(3*pi/2+.001)'),
    ('versin_quadrant_0_offset','close','versin(0*pi/2+.001)','versin(0*pi/2+.001)'),
    ('versin_quadrant_1_offset','close','versin(1*pi/2+.001)','versin(1*pi/2+.001)'),
    ('versin_quadrant_2_offset','close','versin(2*pi/2+.001)','versin(2*pi/2+.001)'),
    ('versin_quadrant_3_offset','close','versin(3*pi/2+.001)','versin(3*pi/2+.001)'),
    ('vercos_quadrant_0_offset','close','vercos(0*pi/2+.001)','vercos(0*pi/2+.001)'),
    ('vercos_quadrant_1_offset','close','vercos(1*pi/2+.001)','vercos(1*pi/2+.001)'),
    ('vercos_quadrant_2_offset','close','vercos(2*pi/2+.001)','vercos(2*pi/2+.001)'),
    ('vercos_quadrant_3_offset','close','vercos(3*pi/2+.001)','vercos(3*pi/2+.001)'),
    ('coversin_quadrant_0_offset','close','coversin(0*pi/2+.001)','coversin(0*pi/2+.001)'),
    ('coversin_quadrant_1_offset','close','coversin(1*pi/2+.001)','coversin(1*pi/2+.001)'),
    ('coversin_quadrant_2_offset','close','coversin(2*pi/2+.001)','coversin(2*pi/2+.001)'),
    ('coversin_quadrant_3_offset','close','coversin(3*pi/2+.001)','coversin(3*pi/2+.001)'),
    ('covercos_quadrant_0_offset','close','covercos(0*pi/2+.001)','covercos(0*pi/2+.001)'),
    ('covercos_quadrant_1_offset','close','covercos(1*pi/2+.001)','covercos(1*pi/2+.001)'),
    ('covercos_quadrant_2_offset','close','covercos(2*pi/2+.001)','covercos(2*pi/2+.001)'),
    ('covercos_quadrant_3_offset','close','covercos(3*pi/2+.001)','covercos(3*pi/2+.001)'),
    ('haversin_quadrant_0_offset','close','haversin(0*pi/2+.001)','haversin(0*pi/2+.001)'),
    ('haversin_quadrant_1_offset','close','haversin(1*pi/2+.001)','haversin(1*pi/2+.001)'),
    ('haversin_quadrant_2_offset','close','haversin(2*pi/2+.001)','haversin(2*pi/2+.001)'),
    ('haversin_quadrant_3_offset','close','haversin(3*pi/2+.001)','haversin(3*pi/2+.001)'),
    ('havercos_quadrant_0_offset','close','havercos(0*pi/2+.001)','havercos(0*pi/2+.001)'),
    ('havercos_quadrant_1_offset','close','havercos(1*pi/2+.001)','havercos(1*pi/2+.001)'),
    ('havercos_quadrant_2_offset','close','havercos(2*pi/2+.001)','havercos(2*pi/2+.001)'),
    ('havercos_quadrant_3_offset','close','havercos(3*pi/2+.001)','havercos(3*pi/2+.001)'),
    ('hacoversin_quadrant_0_offset','close','hacoversin(0*pi/2+.001)','hacoversin(0*pi/2+.001)'),
    ('hacoversin_quadrant_1_offset','close','hacoversin(1*pi/2+.001)','hacoversin(1*pi/2+.001)'),
    ('hacoversin_quadrant_2_offset','close','hacoversin(2*pi/2+.001)','hacoversin(2*pi/2+.001)'),
    ('hacoversin_quadrant_3_offset','close','hacoversin(3*pi/2+.001)','hacoversin(3*pi/2+.001)'),
    ('hacovercos_quadrant_0_offset','close','hacovercos(0*pi/2+.001)','hacovercos(0*pi/2+.001)'),
    ('hacovercos_quadrant_1_offset','close','hacovercos(1*pi/2+.001)','hacovercos(1*pi/2+.001)'),
    ('hacovercos_quadrant_2_offset','close','hacovercos(2*pi/2+.001)','hacovercos(2*pi/2+.001)'),
    ('hacovercos_quadrant_3_offset','close','hacovercos(3*pi/2+.001)','hacovercos(3*pi/2+.001)')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
CREATE TABLE IF NOT EXISTS calculator_postfix_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 320 CHECK (precision BETWEEN 53 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.postfix','tools/mars_calc/tests/test_calculator.c',
     'tests.test_calculator_postfix','calculator_postfix_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_postfix_cases(name,operation,input,expected) VALUES
    ('precedence','=2 =3 =4 * +','2+3*4','14'),
    ('right_associative_power','=2 =3 =2 ^ ^','2^3^2','512'),
    ('parentheses','=2 =3 + =4 *','(2+3)*4','20'),
    ('fractions','=1 =2 / =1 =3 / +','1/2+1/3','5/6'),
    ('unary','=2 neg =3 +','-2+3','1'),
    ('constant','=pi =2 / sin','sin(pi/2)','1'),
    ('angles','degrees:=30 sin =60 cos +','sin(30)+cos(60)','1')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
CREATE TABLE IF NOT EXISTS calculator_annotation_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 320 CHECK (precision BETWEEN 53 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.annotations','tools/mars_calc/tests/test_calc_replay.c',
     'tests.run_calc_replay_tests.annotations','calculator_annotation_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_annotation_cases(name,operation,input,expected) VALUES
    ('empty','','','valid'),
    ('pi','0 7 pi'||char(10),'3.14159','valid'),
    ('two','0 7 pi'||char(10)||'8 15 e'||char(10),'3.14159+2.71828','valid'),
    ('combining_codepoints','2 9 pi'||char(10),'e'||char(769)||'3.14159','valid'),
    ('precomposed_codepoints','1 8 pi'||char(10),char(233)||'3.14159','valid'),
    ('unicode_codepoints','1 8 pi'||char(10),'π3.14159','valid'),
    ('unknown','0 1 unknown'||char(10),'3','invalid'),
    ('negative','-1 1 pi'||char(10),'3','invalid'),
    ('signed','+0 1 pi'||char(10),'3','invalid'),
    ('overflow','42949672960 42949672961 pi'||char(10),'3','invalid'),
    ('reversed','1 0 pi'||char(10),'3','invalid'),
    ('empty_range','0 0 pi'||char(10),'3','invalid'),
    ('past_end','0 8 pi'||char(10),'3.14159','invalid'),
    ('overlap','0 7 pi'||char(10)||'6 8 e'||char(10),'3.141592','invalid'),
    ('unordered','8 15 e'||char(10)||'0 7 pi'||char(10),'3.14159+2.71828','invalid'),
    ('no_newline','0 7 pi','3.14159','invalid'),
    ('extra_field','0 7 pi other'||char(10),'3.14159','invalid'),
    ('trailing_data','0 7 pi'||char(10)||'garbage','3.14159','invalid'),
    ('no_entry','0 7 pi'||char(10),'','invalid')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.replay_catalogue','tools/mars_calc/tests/test_calculator.c',
     'tests.test_calculator_replay_catalogue','calculator_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
CREATE TABLE IF NOT EXISTS calculator_replay_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 320 CHECK (precision BETWEEN 53 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.replay','tools/mars_calc/tests/test_calc_replay.c',
     'tests.run_calc_replay_tests.reference','calculator_replay_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_replay_cases(name,operation,input,expected) VALUES
    ('sqrt_infix','infix','sqrt(2)','1.4142135623730950488016887242096980785696718753769480731767'),
    ('sqrt_rpn','rpn','sqrt(2)','1.4142135623730950488016887242096980785696718753769480731767'),
    ('pi','rpn','π','3.1415926535897932384626433832795028841971693993751058209749'),
    ('e','infix','e','2.7182818284590452353602874713526624977572470936999595749670'),
    ('euler','rpn','γ','0.5772156649015328606065120900824024310421593359399235988058'),
    ('golden','infix','φ','1.6180339887498948482045868343656381177203091798057628621354'),
    ('catalan','rpn','catalan','0.9159655941772190150546035149323841107741493742816721342665'),
    ('apery','infix','apery','1.2020569031595942853997381615114499907649862923404988817923'),
    ('literal','infix','1.2345678901234567890123456789012345678901234567890123456789',
     '1.2345678901234567890123456789012345678901234567890123456789')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
-- Guarded round trips use binary selected precision; every reference is an exactly representable dyadic.
CREATE TABLE IF NOT EXISTS calculator_guard_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 320 CHECK (precision BETWEEN 53 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.guard_roundtrips','tools/mars_calc/tests/test_calc_precision.c',
     'tests.run_calc_precision_tests','calculator_guard_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_guard_cases(name,operation,input,expected,precision) VALUES
    ('i_log_pow10_17','log pow10','i','i',53),
    ('i_pow10_log_17','pow10 log','i','i',53),
    ('i_log_pow10_32','log pow10','i','i',106),
    ('i_pow10_log_32','pow10 log','i','i',106),
    ('i_log_pow10_58','log pow10','i','i',190),
    ('i_pow10_log_58','pow10 log','i','i',190),
    ('negative_i_log_pow10_58','log pow10','-i','-i',190),
    ('negative_i_pow10_log_58','pow10 log','-i','-i',190),
    ('i_log_pow10_direction_58','log pow10 sgn','i','i',190),
    ('i_log_pow10_97','log pow10','i','i',320),
    ('i_pow10_log_97','pow10 log','i','i',320),
    ('i_log_pow10_155','log pow10','i','i',512),
    ('i_pow10_log_155','pow10 log','i','i',512),
    ('i_log_pow10_694','log pow10','i','i',2304),
    ('i_pow10_log_694','pow10 log','i','i',2304),
    ('degrees_six_functions_17','degrees:sin cos tan atan acos asin','45','45',53),
    ('degrees_six_functions_32','degrees:sin cos tan atan acos asin','45','45',106),
    ('degrees_six_functions_97','degrees:sin cos tan atan acos asin','45','45',320),
    ('degrees_six_functions_155','degrees:sin cos tan atan acos asin','45','45',512),
    ('degrees_six_functions_694','degrees:sin cos tan atan acos asin','45','45',2304),
    ('complex_ln_exp','ln exp','0.375+0.25i','0.375+0.25i',320),
    ('complex_exp_ln','exp ln','0.375+0.25i','0.375+0.25i',320),
    ('real_log_pow10','log pow10','1.25','1.25',320),
    ('sine_arcsine','sin asin','0.375','0.375',320),
    ('error_inverse','erf erfinv','0.375','0.375',320),
    ('error_complement_inverse','erfc erfcinv','1.25','1.25',320),
    ('normal_inverse','normal_cdf normal_inv','1.25','1.25',320),
    ('lambert_inverse','xexp lambert_w0','1.25','1.25',320),
    ('lambert_complex_lower_105','lambert_wm1 xexp','5.0','5',348),
    ('lambert_complex_lower_300','lambert_wm1 xexp','5.0','5',996),
    ('lambert_complex_principal_105','lambert_w0 xexp','0.25+0.5i','0.25+0.5i',348),
    ('root_square','sqrt square','2','2',320)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

CREATE TABLE IF NOT EXISTS calculator_complex_display_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL DEFAULT 'display', input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 190 CHECK (precision BETWEEN 53 AND 262144),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.complex_display','tools/mars_calc/tests/test_calc_precision.c',
     'tests.run_calc_precision_tests.display','calculator_complex_display_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_complex_display_cases(name,input,expected) VALUES
    ('real_axis_positive','1+1e-70i','1'),
    ('real_axis_negative','-1-1e-70i','-1'),
    ('imaginary_axis_positive','-1e-70+i','i'),
    ('imaginary_axis_negative','1e-70-i','-i'),
    ('significant_real','1e-55+i','1e-55 + i'),
    ('significant_imaginary','1+1e-55i','1 + 1e-55i'),
    ('near_cutoff_visible','1e-57+i','1e-57 + i'),
    ('near_cutoff_omitted','1+1e-59i','1'),
    ('tiny_real','1e-5000','1e-5000'),
    ('tiny_imaginary','1e-5000i','1e-5000i'),
    ('tiny_balanced','1e-5000+2e-5000i','1e-5000 + 2e-5000i'),
    ('tiny_relative','1e-5000+1e-5100i','1e-5000'),
    ('large_relative','1e5000+1e4900i','1e+5000'),
    ('rounded_unit_coefficient','1e-70+0.'||replace(printf('%80s',''),' ','9')||'i','i')
ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
-- Native Cartesian literals retain exact components independently of calculator expression evaluation.
INSERT INTO calculator_complex_display_cases(name,operation,input,expected,precision) VALUES
    ('integer_last_full_digit','native','99999999999999999','99999999999999999',53),
    ('integer_first_exponent','native','100000000000000000','1e+17',53),
    ('integer_round_down','native','123456789012345674','1.2345678901234567e+17',53),
    ('integer_round_even','native','123456789012345675','1.2345678901234568e+17',53),
    ('integer_negative','native','-123456789012345675','-1.2345678901234568e+17',53),
    ('integer_distant_below_tie','native','123456789012345674'||replace(printf('%1000s',''),' ','9'),
     '1.2345678901234567e+1017',53),
    ('integer_distant_above_tie','native','123456789012345675'||replace(printf('%999s',''),' ','0')||'1',
     '1.2345678901234568e+1017',53),
    ('integer_complex_components','native','100000000000000000+200000000000000000i','1e+17 + 2e+17i',53),
    ('integer_full_at_high_precision','native','123456789012345675','123456789012345675',256)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
                               expected=excluded.expected,precision=excluded.precision;
INSERT INTO calculator_complex_display_cases(name,operation,input,expected) VALUES
    ('exact_small_real','native','1/1'||replace(printf('%80s',''),' ','0')||'+i','1e-80 + i'),
    ('exact_small_imaginary','native','1+1/1'||replace(printf('%80s',''),' ','0')||'i','1 + 1e-80i')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO calculator_complex_display_cases(name,operation,input,expected,precision) VALUES
    ('machine_large_ratio_shown','double','1e200+1e-200i','1e+200 + 1e-200i',2304),
    ('machine_large_ratio_omitted','double','1e200+1e-200i','1e+200',190),
    -- Unified real components share the selected-precision display of other finite values.
    ('qcomplex_balanced','qcomplex','3+4i','3.0 + 4.0i',190),
    ('qcomplex_unit','qcomplex','i','i',190)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
                               expected=excluded.expected,precision=excluded.precision;
INSERT INTO calculator_complex_display_cases(name,operation,input,expected) VALUES
    ('exact_fraction_clipboard','clipboard','1/1'||replace(printf('%80s',''),' ','0'),
     '1/1'||replace(printf('%80s',''),' ','0'))
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Session precision is binary bits; records exercise native storage, not display formatting.
CREATE TABLE IF NOT EXISTS calculator_session_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL DEFAULT 'unchanged',
    precision INTEGER NOT NULL DEFAULT 256 CHECK (precision BETWEEN 53 AND 262144),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.session_numbers','tools/mars_calc/tests/test_calc_session.c',
     'tests.run_calc_session_tests.test_session_numeric_records','calculator_session_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_session_cases(name,operation,input,precision) VALUES
    ('double','0','0.1',256),
    ('double_negative_zero','0','-0',256),
    ('double_subnormal','0','1e-310',256),
    ('qfloat','1','1.2345678901234567890123456789',256),
    ('qfloat_negative_zero','1','-0',256),
    ('qcomplex','2','1.2345678901234567890123456789-2.345678901234567890123456789i',256),
    ('qcomplex_signed_zeros','2','(-0,-0)',256),
    ('integer','3','123456789012345678901234567890123456789012345678901',256),
    ('factorial_below_old_record_limit','factorial','200000',320),
    ('factorial_above_old_record_limit','factorial','300000',320),
    ('factorial_maximum_input','factorial','1000000',320),
    ('rational','4','12345678901234567890123456789/23456789012345678901234567891',256),
    ('mpfr_full_precision','5','sin(1)',777),
    ('mpfr_random','5','rand()',2304),
    ('mpfr_tiny','5','exp(-10000)',512),
    ('constant_pi','constant','pi',777),
    ('constant_e','constant','e',777),
    ('constant_golden_ratio','constant','phi',777),
    ('constant_euler_mascheroni','constant','γ',777),
    ('mpfr_maximum_precision','5','rand()',10000),
    ('cdouble','6','0.125-0.375i',256),
    ('complex_full_precision','7','exp(i/7)',777),
    ('complex_exact_components','7','1/3+2/7i',256),
    ('complex_named_components','7','pi+i',777),
    ('mpfr_negative_zero','encoded','5|777 0 1 0',256),
    ('integer_floating_display','encoded','8|2|3|1',256),
    ('complex_mixed_display','encoded','7|256|7|8|2|3|14|1/3',256),
    ('cdouble_negative_zeros','encoded','6|8000000000000000 8000000000000000',256),
    ('captured_extra_bit','encoded','9|53 -53 0 20000000000001|',256),
    ('captured_extra_bit_negative','encoded','9|53 -53 1 -20000000000001|',256),
    ('reject_capture_without_extra_bits','reject','9|53 0 0 1|',256),
    ('reject_capture_identity','reject','9|53 -53 0 20000000000001|pi',256),
    ('reject_unknown_extended_tag','reject','a|1',256),
    ('reject_unknown_tag','reject','9|1',256),
    ('reject_display_policy','reject','8|3|3|1',256),
    ('reject_display_missing_value','reject','8|2|',256),
    ('reject_nested_display_policy','reject','8|2|8|1|3|1',256),
    ('reject_display_nested_complex','reject','7|256|16|8|2|7|256|3|3|13|1',256),
    ('reject_expression','reject','3|rand()',256),
    ('reject_nonfinite','reject','0|7ff0000000000000',256),
    ('reject_nan','reject','0|7ff8000000000000',256),
    ('reject_trailing_data','reject','0|3ff0000000000000 extra',256),
    ('reject_missing_component','reject','2|0000000000000000',256),
    ('reject_zero_denominator','reject','4|1/0',256),
    ('reject_zero_precision','reject','5|0 0 0 1',256),
    ('reject_excessive_precision','reject','5|1048577 0 0 1',256),
    ('reject_overlong_significand','reject','5|53 0 0 20000000000001',256),
    ('reject_complex_length','reject','7|256|9999999|0|0000000000000000',256),
    ('reject_nested_complex','reject','7|256|4|7|xx0|0000000000000000',256)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,precision=excluded.precision;
INSERT INTO calculator_session_cases(name,operation,input,precision) VALUES
    ('rational_tiny_small_caller','4','1/1'||replace(printf('%300s',''),' ','0')||'1',4096),
    ('rational_large_small_caller','4','1'||replace(printf('%300s',''),' ','0')||'1/3',4096)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,precision=excluded.precision;
WITH source(value) AS (SELECT '4|1/1'||replace(printf('%300s',''),' ','0')||'1')
INSERT INTO calculator_session_cases(name,operation,input,precision)
SELECT 'complex_exact_small_caller','encoded','7|4096|'||length(value)||'|'||value||'4|2/7',4096 FROM source WHERE 1
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,precision=excluded.precision;
WITH source(value) AS (SELECT '4|1/1'||replace(printf('%300s',''),' ','0')||'1')
INSERT INTO calculator_session_cases(name,operation,input,precision)
SELECT 'complex_mixed_small_caller','encoded','7|4096|'||length(value)||'|'||value||'5|4096 -3 0 1|',4096 FROM source WHERE 1
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,precision=excluded.precision;
-- The shared case loader caps its ordinary precision field at 10000; this expected selected precision is binary bits.
UPDATE calculator_session_cases SET expected='262144' WHERE name='mpfr_maximum_precision';

CREATE TABLE IF NOT EXISTS calculator_family_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL DEFAULT 'family',
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 77 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.families','tools/mars_calc/tests/test_calculator.c','tests.test_calculator_families',
     'calculator_family_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
-- Free scientific-cell masks captured from the native grid; low/high words use row-major active-column indices.
INSERT INTO calculator_family_cases(name,input,expected) VALUES
    ('compact','0 0 0000000000000000 0000000000000000','0'),
    ('rpn_one_column','1 0 0002040010080080 0000000000000000','1'),
    ('rpn_two_columns','2 0 0e00000001410301 0000000000000000','1'),
    ('rpn_three_columns','3 0 010080401a0c0e03 000000000000000f','1'),
    ('rpn_one_row','0 1 0000001000000900 0000000000000000','1'),
    ('rpn_two_rows','0 2 000004001001e380 0000000000000000','1'),
    ('rpn_two_rows_alternate','0 2 000004000001e780 0000000000000000','1'),
    ('rpn_three_rows','0 3 3000000400610f80 0000000000000000','1'),
    ('rpn_four_rows','0 4 000001001843ff80 000000000000000c','1'),
    ('rpn_mixed_one','1 1 0600000004006780 0000000000000000','1'),
    ('rpn_mixed_tall','1 2 00000002000fdf80 0000000000000003','1'),
    ('rpn_mixed_wide','2 1 0000000343039f01 000000000000000e','1'),
    ('infix_four_rows','0 4 000000001843ffa0 000000000000000c','1'),
    ('infix_three_columns','3 0 01008040180c0f03 000000000000000f','1'),
    ('rpn_four_columns','4 0 c0300c01d0703c07 0000000000000f80','1'),
    ('rpn_mixed_three','1 3 0000010007efff80 0000000000000180','1'),
    ('rpn_five_rows','0 5 0000400610ffff80 0000000000000300','1'),
    ('rpn_mixed_square','2 2 00000343037f7f01 0000000000000e00','1'),
    ('infix_four_columns','4 0 c0300c01c0703e07 0000000000000f80','1'),
    ('infix_mixed_three','1 3 0000000007efffc0 0000000000000180','1'),
    ('infix_five_rows','0 5 0000000610ffffa0 0000000000000300','1'),
    ('infix_mixed_square','2 2 00000303037f7f81 0000000000000e00','1')
ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;

CREATE TABLE IF NOT EXISTS calculator_presentation_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 77 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.presentations','tools/mars_calc/tests/test_calculator.c','tests.test_calculator_presentations',
     'calculator_presentation_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_presentation_cases(name,operation,input,expected) VALUES
    ('decimal_half','decimal','1/2','0.5'),
    ('decimal_complex','decimal','1/2+1/4i','0.5 + 0.25i'),
    ('decimal_integer','decimal','42','42'),
    ('decimal_cosine_zero','decimal','cos(0)','1.0'),
    ('decimal_tangent_zero','decimal','tan(0)','0.0'),
    ('grid_cosine_zero','grid_decimal','cos(0)','1.0'),
    ('decimal_rounded_integer','decimal','sqrt(4)','2.0'),
    ('decimal_negative_integer','decimal','-2','-2'),
    ('decimal_inexact_integer','decimal','1.0','1.0'),
    ('decimal_factorial_integer','decimal','5!','120'),
    ('decimal_gamma_integer_input','decimal','gamma(5)','24.0'),
    ('decimal_partition_integer','decimal','partition(5)','7'),
    ('decimal_fibonacci_integer','decimal','fibonacci(10)','55'),
    ('decimal_integer_power','decimal','2^3','8'),
    ('decimal_fractional_power','decimal','2^-1','0.5'),
    ('decimal_floating_power','decimal','2.0^3','8.0'),
    ('decimal_floating_exponent','decimal','2^3.0','8.0'),
    ('decimal_cosine_arithmetic','decimal','cos(0)+1','2.0'),
    ('decimal_zero','decimal','0','0'),
    ('decimal_negative_zero','decimal','-0.0','-0.0'),
    ('decimal_sine_pi','decimal','sin(pi)','0.0'),
    ('decimal_cosine_half_pi','decimal','cos(pi/2)','0.0'),
    ('decimal_difference_zero','decimal','3-3','0'),
    ('decimal_negative','decimal','-1/8','-0.125'),
    ('percent_half','percent','1/2','50%'),
    ('percent_decimal','percent','0.355','35.5%'),
    ('percent_negative','percent','-0.125','-12.5%'),
    ('percent_zero','percent','0','0%'),
    ('percent_negative_zero','percent','-0.0','-0%'),
    ('percent_over_one','percent','2.5','250%'),
    ('percent_small','percent','0.00001','0.001%'),
    ('percent_complex','percent','1+i',''),
    ('fraction_half','fraction','1/2','½'),
    ('fraction_third','fraction','1/3','⅓'),
    ('fraction_improper','fraction','17/6','2⅚'),
    ('fraction_mixed_thirds','fraction','5/3','1⅔'),
    ('fraction_mixed_negative','fraction','-17/6','-2⅚'),
    ('fraction_mixed_stacked','fraction','47/35','1¹²⁄₃₅'),
    ('fraction_mixed_integer','fraction','12/6','2'),
    ('fraction_mixed_large_whole','fraction','12345678901234567890+5/6','12345678901234567890⅚'),
    ('fraction_mixed_approximation','fraction','2.5','2½'),
    ('fraction_mixed_negative_approximation','fraction','-2.5','-2½'),
    ('fraction_mixed_complex','fraction','5/3+17i/6','1⅔ + 2⅚i'),
    ('fraction_mixed_negative_complex','fraction','-17/6-7i/3','-2⅚ - 2⅓i'),
    ('fraction_mixed_imaginary','fraction','17i/6','2⅚i'),
    ('fraction_complex','fraction','1/2+1/3i','½ + ⅓i'),
    ('fraction_approximation','fraction','0.355','⁷¹⁄₂₀₀'),
    ('beta_decimal','decimal','beta(4,2)','0.05'),
    ('beta_fraction','fraction','beta(4,2)','¹⁄₂₀'),
    ('beta_fraction_seven_eight','fraction','beta(7,8)','¹⁄₂₄₀₂₄'),
    ('beta_fraction_swapped','fraction','beta(2,4)','¹⁄₂₀'),
    ('beta_unit_fraction','fraction','beta(1,5)','⅕'),
    ('dms_radians','dms','pi/2','90°00′00″'),
    ('grid_real','grid_decimal','5','5'),
    ('grid_complex_positive','grid_decimal','3+4i','3' || char(10) || '+ 4'),
    ('grid_complex_negative','grid_decimal','3-4i','3' || char(10) || '- 4'),
    ('grid_imaginary_unit','grid_decimal','i',''),
    ('grid_negative_imaginary_unit','grid_decimal','-i','-'),
    ('grid_imaginary_positive','grid_decimal','2i','2'),
    ('grid_imaginary_negative','grid_decimal','-2i','-2'),
    ('grid_imaginary_fraction','grid_fraction','i/2','½'),
    ('grid_hidden_real','grid_decimal','1e-100+2i','2'),
    ('grid_hidden_imaginary','grid_decimal','1+1e-100i','1'),
    ('grid_zero','grid_decimal','0','0'),
    ('grid_sine_pi','grid_decimal','sin(pi)','0.0'),
    ('grid_negative_zero','grid_decimal','-0.0','-0.0'),
    ('fraction_zero','fraction','0','0'),
    ('grid_zero_imaginary','grid_decimal','3+0i','3'),
    ('grid_fraction_real','grid_fraction','1/2','½'),
    ('grid_fraction_complex','grid_fraction','1/2+1/3i','½' || char(10) || '+ ⅓'),
    ('grid_mixed_real','grid_fraction','17/6','2⅚'),
    ('grid_mixed_complex','grid_fraction','5/3-17i/6','1⅔' || char(10) || '- 2⅚')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO calculator_presentation_cases(name,operation,input,expected,precision) VALUES
    ('mixed_decimal','decimal','1/2+79.33737502024936792276359287711622819061324674312003087844i',
     '0.5 + 79.33737502024936792276359287711622819061324674312003087844i',58),
    ('mixed_fraction','fraction','1/2+79.33737502024936792276359287711622819061324674312003087844i',
     '½ + 79.33737502024936792276359287711622819061324674312003087844i',58),
    ('mixed_inferred_fraction','fraction','1/2+0.355i','½ + ⁷¹⁄₂₀₀i',58),
    ('mixed_repeating_boundary','fraction','1/2+0.'||replace(printf('%58s',''),' ','3')||'i','½ + ⅓i',58),
    ('mixed_truncated_repeat','fraction','1/2+0.'||replace(printf('%40s',''),' ','3')||'i',
     '½ + 0.'||replace(printf('%40s',''),' ','3')||'i',58),
    ('mixed_partial_repeat_24','fraction','1/2+0.121232445665646546121232i',
     '½ + ¹⁷⁴⁹³⁸⁵⁹⁴⁰³⁴¹²²⁄₁₄₄₃₀₀₁₄₄₃₀₀₁₄₄₃i',24)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,
                              precision=excluded.precision;

-- Precision here is the binary display selection, independently of the caller's numerical context.
CREATE TABLE IF NOT EXISTS calculator_fraction_approximation_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 190 CHECK (precision BETWEEN 53 AND 262144),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.fraction_approximations','tools/mars_calc/tests/test_calc_fractions.c',
     'tests.run_calc_fraction_tests','calculator_fraction_approximation_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_fraction_approximation_cases(name,operation,input,expected,precision) VALUES
    ('decimal_half','ratio','0.5','1/2',190),
    ('decimal_eighth','ratio','0.125','1/8',190),
    ('decimal_tenth','ratio','0.1','1/10',190),
    ('decimal_thousandth','ratio','0.001','1/1000',190),
    ('decimal_dyadic','ratio','0.00000762939453125','1/131072',190),
    ('decimal_power_five','ratio','0.0000001024','1/9765625',190),
    ('decimal_355','ratio','0.355','71/200',190),
    ('decimal_negative','ratio','-0.355','-71/200',190),
    ('decimal_computed','ratio','sin(asin(0.355))','71/200',190),
    ('mixed_half','mixed','2.5','2½',190),
    ('mixed_negative_half','mixed','-2.5','-2½',190),
    ('mixed_repeating_thirds','mixed','1.'||replace(printf('%57s',''),' ','6'),'1⅔',190),
    ('mixed_computed','mixed','sin(asin(0.5))+2','2½',190),
    ('mixed_components','mixed','2.5-3.125i','2½ - 3⅛i',190),
    ('decimal_complex','ratio','0.355+0.125i','71/200+1/8i',190),
    ('decimal_negative_complex','ratio','-0.355-0.125i','-71/200-1/8i',190),
    ('decimal_mixed_complex','ratio','1/3-0.125i','1/3-1/8i',190),
    ('decimal_small_power_ten','decimal','0.0001','',190),
    ('decimal_large_power_ten','decimal','1e-40','',190),
    ('decimal_tiny','decimal','1e-120','',190),
    ('irrational_pi','decimal','pi','',190),
    ('irrational_sqrt_two','decimal','sqrt(2)','',190),
    ('irrational_e','decimal','e','',190),
    ('irrational_phi','decimal','phi','',190),
    ('full_repeating_third','ratio','0.'||replace(printf('%58s',''),' ','3'),'1/3',190),
    ('full_repeating_two_thirds','ratio','0.'||replace(printf('%58s',''),' ','6'),'2/3',190),
    ('full_repeating_nines','ratio','0.'||replace(printf('%58s',''),' ','9'),'1',190),
    ('truncated_forty_threes','decimal','0.'||replace(printf('%40s',''),' ','3'),'',190),
    ('truncated_fifty_seven_threes','decimal','0.'||replace(printf('%57s',''),' ','3'),'',190),
    ('truncated_twenty_threes','decimal','0.'||replace(printf('%20s',''),' ','3'),'',190),
    ('full_repeating_seventh','ratio','0.'||replace(printf('%9s',''),' ','142857')||'1428','1/7',190),
    ('partial_repeating_group_24','ratio','0.121232445665646546121232','174938594034122/1443001443001443',77),
    ('partial_repeating_group_custom_24','ratio','0.121232445665646546121232','174938594034122/1443001443001443',79),
    ('partial_repeating_group_negative','ratio','-0.121232445665646546121232','-174938594034122/1443001443001443',77),
    ('partial_group_at_larger_precision','decimal','0.121232445665646546121232','',190),
    ('denominator_at_limit','ratio','1.0/(10^37+1)','1/'||'1'||replace(printf('%36s',''),' ','0')||'1',190),
    ('denominator_above_limit','decimal','1.0/(10^38+1)','',190),
    ('explicit_fraction_above_limit','ratio','1/(10^49+1)','1/'||'1'||replace(printf('%48s',''),' ','0')||'1',190),
    ('large_numerator','mixed','1000000000000000000.355','1000000000000000000⁷¹⁄₂₀₀',190),
    ('zero','ratio','0.0','0',190),
    ('negative_zero','decimal','-0.0','',190),
    ('high_precision_third','ratio','0.'||replace(printf('%603s',''),' ','3'),'1/3',2000),
    ('high_precision_truncated','decimal','0.'||replace(printf('%400s',''),' ','3'),'',2000)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,
    precision=excluded.precision;

CREATE TABLE IF NOT EXISTS calculator_function_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 77 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.functions','tools/mars_calc/tests/test_calculator.c','tests.test_calculator_function_aliases',
     'calculator_function_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_function_cases(name,operation,input,expected) VALUES
    ('inverse_sine','same','arcsin','asin'),
    ('normal_quantile','same','normal_quantile','normal_inv'),
    ('inverse_cosine','same','arccos','acos'),
    ('inverse_tangent','same','arctan','atan'),
    ('factorial','same','fact','factorial'),
    ('square','same','sqr','square'),
    ('addition','same','add','+'),
    ('subtraction','same','sub','-'),
    ('multiplication','same','mul','*'),
    ('division','same','div','/'),
    ('power','same','pow','^'),
    ('logarithm_short','same','lg','log'),
    ('logarithm_base','same','log10','log'),
    ('hyperbolic','different','sinh','sin'),
    ('inverse_hyperbolic','different','asinh','asin'),
    ('gamma','different','gamma','factorial'),
    ('angle_constructor','different','dms','degrees'),
    ('remainder','different','mod','%'),
    ('keypad_sine','keypad','sin','yes'),
    ('keypad_inverse_alias','keypad','arcsin','yes'),
    ('keypad_inverse_hyperbolic','keypad','acosh','yes'),
    ('keypad_factorial_alias','keypad','fact','yes'),
    ('keypad_log_alias','keypad','lg','yes'),
    ('keypad_square_alias','keypad','sqr','yes'),
    ('keypad_multiply_alias','keypad','mul','yes'),
    ('keypad_percent','keypad','%','yes'),
    ('keypad_gamma_excluded','keypad','gamma','no'),
    ('keypad_random_excluded','keypad','rand','no'),
    ('keypad_remainder_excluded','keypad','mod','no'),
    ('keypad_binomial_excluded','keypad','binomial','no'),
    ('keypad_constant_not_function','keypad','pi','no'),
    ('keypad_exponent_not_function','keypad','EE','no'),
    ('keypad_unknown','keypad','unknown_function','no')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

CREATE TABLE IF NOT EXISTS calculator_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 77 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
CREATE INDEX IF NOT EXISTS calculator_cases_operation ON calculator_cases(operation,name);

-- Principal roots use the same real or complex orders in Infix and RPN.
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('root_complex_order_infix','infix','root(i,i)','4.81047738096535165547303566670383312639017087466453494002081548924255190489158213674870476658388335465728222273569912926220334572064634398558555335191808939609703920810555740200737410329080821986686770013517826'),
    ('root_complex_order_rpn','rpn','=i =i root','4.81047738096535165547303566670383312639017087466453494002081548924255190489158213674870476658388335465728222273569912926220334572064634398558555335191808939609703920810555740200737410329080821986686770013517826'),
    ('root_fractional_order_infix','infix','root(64,1.5)','16'),
    ('root_fractional_order_rpn','rpn','=64 =1.5 root','16'),
    ('root_negative_order_infix','infix','root(16,-2)','0.25'),
    ('root_negative_order_rpn','rpn','=16 =-2 root','0.25'),
    ('root_unit_order_infix','infix','root(i,1)','i'),
    ('root_zero_order_rejected','reject','root(i,0)','0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('gamma_lower_infix','infix','gammainv_m1(gamma(1e-47))','1e-47'),
    ('gamma_lower_rpn','rpn','=gamma(1e-47) gammainv_m1','1e-47'),
    ('loggamma_lower_infix','infix','lgammainv_m1(lgamma(1e-47))','1e-47'),
    ('loggamma_lower_rpn','rpn','=lgamma(1e-47) lgammainv_m1','1e-47'),
    ('gamma_principal_alias','infix','Γ₀⁻¹(1)','2'),
    ('gamma_lower_alias','infix','Γ₋₁⁻¹(1)','1'),
    ('fraction_after_ascii_constant','infix','i¹⁄₂','0.5i'),
    ('fraction_after_pi_constant','infix','cos(pi¹⁄₂)','0'),
    ('gamma_lower_alias_rpn','rpn','=1 Γ₋₁⁻¹','1'),
    ('loggamma_lower_alias','infix','lnΓ₋₁⁻¹(0)','1'),
    ('loggamma_lower_alias_rpn','rpn','=0 lnΓ₋₁⁻¹','1'),
    ('zetainv_infix','infix','zetainv(zeta(2))','2'),
    ('zetainv_rpn','rpn','=zeta(2) zetainv','2'),
    ('zetainv_zero_fallback','infix','zeta(zetainv(0))','0'),
    ('zetainvn_infix','infix','zeta(zetainvn(0,1))','0'),
    ('zetainvn_rpn','rpn','=0 =1 zetainvn zeta','0'),
    ('zetainvn_alias','infix','zeta(zetainv_n(0,-1))','0'),
    ('zetainvn_symbol','infix','zeta(ζₙ⁻¹(0,1))','0'),
    ('zetainvn_zero_index','reject','zetainvn(0,0)','NAN'),
    ('zetainvn_fractional_index','reject','zetainvn(0,1/2)','NAN'),
    ('digammainv_infix','infix','digammainv(digamma(2))','2'),
    ('digammainv_rpn','rpn','=digamma(2) digammainv','2'),
    ('trigammainv_infix','infix','trigammainv(trigamma(2))','2'),
    ('trigammainv_rpn','rpn','=trigamma(2) trigammainv','2'),
    ('tetragammainv_infix','infix','tetragammainv(polygamma(2,2))','2'),
    ('tetragammainv_rpn','rpn','=polygamma(2,2) tetragammainv','2'),
    ('E1inv_infix','infix','invE1(E1(2))','2'),
    ('E1inv_rpn','rpn','=E1(2) invE1','2'),
    ('Eiinv_infix','infix','invEi(Ei(2))','2'),
    ('Eiinv_rpn','rpn','=Ei(2) invEi','2'),
    ('Liinv_infix','infix','invLi(Li(2))','2'),
    ('Liinv_rpn','rpn','=Li(2) invLi','2'),
    ('diloginv_infix','infix','diloginv(dilog(-0.5))','-0.5'),
    ('diloginv_rpn','rpn','=dilog(-0.5) diloginv','-0.5'),
    ('polylog1inv_infix','infix','polylog1inv(polylog1(0.5))','0.5'),
    ('polylog1inv_rpn','rpn','=polylog1(0.5) polylog1inv','0.5'),
    ('lgammainv_infix','infix','lgammainv(lgamma(2))','2'),
    ('lgammainv_rpn','rpn','=lgamma(2) lgammainv','2'),
    ('factorialinv_infix','infix','factorialinv(gamma(1+2))','2'),
    ('factorialinv_rpn','rpn','=gamma(1+2) factorialinv','2'),
    ('normal_pdfinv_infix','infix','normal_pdfinv(normal_pdf(2))','2'),
    ('normal_pdfinv_rpn','rpn','=normal_pdf(2) normal_pdfinv','2'),
    ('normal_logpdfinv_infix','infix','normal_logpdfinv(normal_logpdf(2))','2'),
    ('normal_logpdfinv_rpn','rpn','=normal_logpdf(2) normal_logpdfinv','2'),
    ('sincinv_infix','infix','invsinc(sinc(0.5))','0.5'),
    ('sincinv_rpn','rpn','=sinc(0.5) invsinc','0.5'),
    ('clausen2inv_infix','infix','clausen2inv(clausen2(0.5))','0.5'),
    ('clausen2inv_rpn','rpn','=clausen2(0.5) clausen2inv','0.5'),
    ('zetapinv_infix','infix','zetapinv(zetap(2))','2'),
    ('zetapinv_rpn','rpn','=zetap(2) zetapinv','2'),
    ('hurwitz_exponent_infix','infix','invzetah_s(zetah(2,1.5),1.5)','2'),
    ('hurwitz_shift_infix','infix','invzetah_a(zetah(2,1.5),2)','1.5'),
    ('hurwitz_exponent_rpn','rpn','=zetah(2,1.5) =1.5 invzetah_s','2'),
    ('hurwitz_shift_rpn','rpn','=zetah(2,1.5) =2 invzetah_a','1.5')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('clausen_inverse_degrees','degrees','clausen2inv(clausen2(45))','45')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator','tools/mars_calc/tests/test_calculator.c','tests.test_calculator_cases','calculator_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('precedence','infix','2+3*4','14'),
    ('grouping','infix','(2+3)*4','20'),
    ('power_right','infix','2^3^2','512'),
    ('unary_below_power','infix','-2^2','-4'),
    ('negative_exponent','infix','2^-3','1/8'),
    ('implicit_groups','infix','2(3+4)(5-2)','42'),
    ('implicit_constant','infix','2pi/pi','2'),
    ('decimal_scientific','infix','1.25e-3*800','1'),
    ('fractions_exact','infix','1/3+2/3','1'),
    ('percent','infix','200*12.5%','25'),
    ('unicode_operators','infix','8÷2×3−1','11'),
    ('unicode_pi','infix','π/pi','1'),
    ('unicode_pi_operator','infix','π÷pi','1'),
    ('complex','infix','(1+2i)*(3-4i)','11+2i'),
    ('sin','infix','sin(0)','0'),
    ('cos','infix','cos(0)','1'),
    ('tan','infix','tan(0)','0'),
    ('asin','infix','asin(0)','0'),
    ('asin_nonzero','infix','asin(0.5)','0.5235987755982988730771072305465838140328615665625176368291574320513027343810348331046724708903528446'),
    ('rpn_asin_nonzero','rpn','=0.5 asin','0.5235987755982988730771072305465838140328615665625176368291574320513027343810348331046724708903528446'),
    ('acos_nonzero','infix','acos(0.5)','1.0471975511965977461542144610931676280657231331250352736583148641026054687620696662093449417807056893'),
    ('rpn_acos_nonzero','rpn','=0.5 acos','1.0471975511965977461542144610931676280657231331250352736583148641026054687620696662093449417807056893'),
    ('atan_nonzero','infix','atan(1)','0.7853981633974483096156608458198757210492923498437764552437361480769541015715522496570087063355292669'),
    ('rpn_atan_nonzero','rpn','=1 atan','0.7853981633974483096156608458198757210492923498437764552437361480769541015715522496570087063355292669'),
    ('acos','infix','acos(1)','0'),
    ('atan','infix','atan(0)','0'),
    ('sinh','infix','sinh(0)','0'),
    ('cosh','infix','cosh(0)','1'),
    ('tanh','infix','tanh(0)','0'),
    ('sqrt','infix','sqrt(9)','3'),
    ('sqrt_precision','infix','sqrt(2.0)','1.414213562373095048801688724209698078569671875376948073176679737990732478462107039'),
    ('ln','infix','ln(1)','0'),
    ('log','infix','log(100)','2'),
    ('exp','infix','exp(0)','1'),
    ('abs','infix','abs(3+4i)','5'),
    ('neg','infix','neg(3)','-3'),
    ('inv','infix','inv(4)','1/4'),
    ('square','infix','square(5)','25'),
    ('pow','infix','pow(3,4)','81'),
    ('mod','infix','mod(17,5)','2'),
    ('uppercase','infix','SQRT(16)','4'),
    ('roundtrip_fraction','roundtrip','9/4','9/4'),
    ('roundtrip_complex_fraction','roundtrip','1/3+(2/7)*i','1/3+2/7i'),
    ('roundtrip_real_complex','roundtrip','(1/3+i)-i','1/3'),
    ('roundtrip_sqrt','roundtrip','sqrt(2.0)','1.414213562373095048801688724209698078569671875376948073176679737990732478462107039'),
    ('roundtrip_negative_zero','roundtrip','-0.0','0'),
    ('rpn_order','rpn','=9 =4 /','9/4'),
    ('rpn_subtract','rpn','=9 =4 -','5'),
    ('rpn_power','rpn','=2 =3 ^','8'),
    ('rpn_scientific','rpn','=9 sqrt =4 + square','49'),
    ('rpn_percent','rpn','=25 %','1/4'),
    ('rpn_swap','rpn','=2 =3 @swap -','1'),
    ('rpn_dup_drop','rpn','=3 @dup * =7 @drop','9'),
    ('rpn_undo','rpn','=3 =4 + @undo','4'),
    ('rpn_roll_down','rpn','=1 =2 =3 @roll_down','2'),
    ('rpn_roll_up','rpn','=1 =2 =3 @roll_up','1'),
    ('rpn_roll_inverse','rpn','=1 =2 =3 @roll_down @roll_up','3'),
    ('rpn_roll_cycle','rpn','=1 =2 =3 @roll_down @roll_down @roll_down','3'),
    ('rpn_roll_down_order','rpn','=1 =2 =3 @roll_down =10 * + =10 * +','213'),
    ('rpn_roll_up_order','rpn','=1 =2 =3 @roll_up =10 * + =10 * +','132'),
    ('rpn_roll_undo','rpn','=1 =2 =3 @roll_up @undo','3'),
    ('rpn_roll_singleton','rpn','=7 @roll_down @roll_up','7'),
    ('rpn_roll_down_fraction','rpn_exact','=1/3 =2/3 =5/7 @roll_down','2/3'),
    ('rpn_roll_up_fraction','rpn_exact','=1/3 =2/3 =5/7 @roll_up','1/3'),
    ('rpn_memory','rpn','=9 @ms @drop @mr','9'),
    ('reject_name','reject','matrix(1,2)',''),
    ('reject_binding','reject','x+2',''),
    ('reject_trailing','reject','1 2',''),
    ('reject_function_arity','reject','sqrt(1,2)',''),
    ('reject_missing_argument','reject','pow(2)',''),
    ('reject_parenthesis','reject','(1+2',''),
    ('reject_divide_zero','reject','1/0',''),
    ('reject_power_budget','reject','2^1000001',''),
    ('reject_empty','reject','','')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Exact fractional input, native rendering round-trips and malformed fraction validation.
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('beta_infix_exact','exact','beta(4,2)','1/20'),
    ('beta_rpn_seven_eight','rpn_exact','=7 =8 beta','1/24024'),
    ('beta_rpn_exact','rpn_exact','=4 =2 beta','1/20'),
    ('beta_rpn_swapped','rpn_exact','=2 =4 beta','1/20'),
    ('fraction_add','exact','1/2+1/3','5/6'),
    ('fraction_subtract','exact','7/8-1/3','13/24'),
    ('fraction_multiply','exact','(2/3)*(9/4)','3/2'),
    ('fraction_divide','exact','(2/3)/(4/5)','5/6'),
    ('fraction_large','exact','123456789012345678901234567890/7+1/7','123456789012345678901234567891/7'),
    ('fraction_marker','exact','1⁄2+1⁄3','5/6'),
    ('fraction_marker_power','exact','2⁄3^2','4/9'),
    ('fraction_marker_factorial','exact','3⁄1!','6'),
    ('fraction_glyphs','exact','½+⅓','5/6'),
    ('fraction_stacked','exact','¹²⁄₃₅+²³⁄₃₅','1'),
    ('fraction_stacked_reduce','exact','¹²³⁄₄₅₆','41/152'),
    ('fraction_mixed','exact','2½+⅓','17/6'),
    ('fraction_mixed_space','exact','2 ½+1⁄3','17/6'),
    ('fraction_mixed_stacked','exact','2¹⁄₂','5/2'),
    ('fraction_one_two_thirds','exact','1⅔','5/3'),
    ('fraction_one_two_thirds_space','exact','1 ⅔','5/3'),
    ('fraction_one_two_thirds_stacked','exact','1²⁄₃','5/3'),
    ('fraction_mixed_entry_long_fields','exact','23⁴⁵⁄₆₇','1586/67'),
    ('fraction_mixed_entry_no_glyph','exact','1¹²⁄₃₅','47/35'),
    ('fraction_mixed_entry_negative','exact','-1⅔','-5/3'),
    ('fraction_mixed_entry_product','exact','(1⅔)*3','5'),
    ('fraction_entry_leading_zero','exact','²⁄₀₃','2/3'),
    ('fraction_whole_plus_fraction','exact','1+2⁄3','5/3'),
    ('fraction_help_infix_product','exact','(1⁄2+1⁄3)*6','5'),
    ('fraction_mixed_negative','exact','-2½-⅓','-17/6'),
    ('fraction_mixed_power','exact','2½^2','25/4'),
    ('fraction_complex','exact','½+⅓i','1/2+1/3i'),
    ('fraction_complex_product','exact','(½+⅓i)*(½-⅓i)','13/36'),
    ('fraction_rpn','rpn_exact','=1⁄3 =1⁄6 +','1/2'),
    ('fraction_rpn_glyph','rpn_exact','=½ =⅓ +','5/6'),
    ('fraction_rpn_mixed','rpn_exact','=2½ =⅓ +','17/6'),
    ('fraction_help_rpn_product','rpn_exact','=1⁄2 =1⁄3 + =6 *','5'),
    ('fraction_help_rpn_mixed','rpn_exact','=1 =2⁄3 +','5/3'),
    ('fraction_entry_rpn_mixed','rpn_exact','=1⅔ =3 *','5'),
    ('fraction_zero_denominator','reject','1⁄0',''),
    ('fraction_stacked_zero_denominator','reject','¹⁄₀',''),
    ('fraction_missing_denominator','reject','1⁄',''),
    ('fraction_missing_numerator','reject','⁄2',''),
    ('fraction_duplicate_separator','reject','1⁄⁄2',''),
    ('fraction_incomplete_stacked','reject','²⁄',''),
    ('fraction_improper_mixed','reject','2³⁄₂',''),
    ('fraction_decimal_mixed','reject','2.5½',''),
    ('fraction_factorial_noninteger','infix','3⁄2!',
     '1.3293403881791370204736256125058588870981620920917903461603558423896834634433')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Unary answer operations consume the retained decimal operand after DMS presentation.
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('answer_sqrt','answer:sqrt','9','3'),
    ('answer_sin','answer:sin','pi/2','1'),
    ('answer_cos','answer:cos','pi','-1'),
    ('answer_square','answer:square','3','9'),
    ('answer_reciprocal','answer:inv','4','1/4'),
    ('answer_percent','answer:%','25','1/4'),
    ('answer_negate','answer:neg','2.5','-2.5'),
    ('answer_factorial','answer:factorial','5','120'),
    ('answer_gamma','answer:gamma','6','120')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

CREATE TABLE IF NOT EXISTS calculator_preferences_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL DEFAULT 'preferences',
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 77 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.preferences','tools/mars_calc/tests/test_calc_preferences.c','tests.run_calc_preferences_tests',
     'calculator_preferences_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_preferences_cases(name,input,expected) VALUES
    ('sound_on','sound=on
','1 320 5 0 830 942 1'),
    ('sound_off','sound=off
','1 320 5 0 830 942 0'),
    ('sound_invalid','sound=invalid
','1 320 5 0 830 942 0'),
    ('sound_duplicates','sound=off
sound=on
sound=invalid
','1 320 5 0 830 942 1'),
    ('sound_mixed_preferences','mode=rpn
precision=512
skin=5
angle=degrees
width=900
height=1000
sound=on
','1 512 5 1 900 1000 1'),
    ('empty','','1 320 5 0 830 942 0'),
    ('saved_compact_earth_infix','mode=infix
precision=256
skin=0
width=640
height=720
','0 256 0 0 640 720 0'),
    ('rpn_custom','mode=rpn
precision=1000
skin=5
','1 1000 5'),
    ('limits','mode=infix
precision=262144
skin=63
','0 262144 63'),
    ('invalid_fields','mode=unknown
precision=52
skin=64
','1 320 5'),
    ('invalid_numeric','mode=rpn
precision=256.5
skin=-1
','1 320 5'),
    ('overflow','precision=999999999999999999999999
skin=999999999999999999999999
','1 320 5'),
    ('unknown_and_space',' # comment
future=anything
 mode = rpn
 precision = 512
 skin = 1
','1 512 1'),
    ('window_size','width=900
height=1000
','1 320 5 0 900 1000'),
    ('window_size_partial','width=840
','1 320 5 0 840 942'),
    ('window_size_invalid','width=0
height=-1
','1 320 5 0 830 942'),
    ('window_size_overflow','width=32769
height=999999999999999999999999999
','1 320 5 0 830 942'),
    ('window_size_duplicate','width=800
height=900
width=920
height=bad
','1 320 5 0 920 900'),
    ('duplicates','mode=rpn
mode=infix
precision=512
precision=bad
skin=3
skin=4
','0 512 4')
ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;

-- Complete numerical catalogue: independent values, identities, aliases and bounded argument validation.
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('extended_re','infix','re(3+4i)','3'),
    ('extended_real','infix','real(3+4i)','3'),
    ('extended_im','infix','im(3+4i)','4'),
    ('extended_imag','infix','imag(3+4i)','4'),
    ('extended_conj','infix','conj(3+4i)','3-4i'),
    ('extended_arg','infix','arg(1)','0'),
    ('extended_floor','infix','floor(-1.25)','-2'),
    ('extended_ceil','infix','ceil(-1.25)','-1'),
    ('extended_round','infix','round(1.5)','2'),
    ('extended_cubrt','infix','cubrt(27)','3'),
    ('extended_cbrt','infix','cbrt(27)','3'),
    ('extended_sgn','infix','sgn(-2/7)','-1'),
    ('extended_sign','infix','sign(-2/7)','-1'),
    ('extended_step','infix','step(0)','1/2'),
    ('extended_rect','infix','rect(0)','1'),
    ('extended_tri','infix','tri(0)','1'),
    ('extended_circ','infix','circ(0)','1'),
    ('extended_sinc','infix','sinc(0)','1'),
    ('extended_lg','infix','lg(1000)','3'),
    ('extended_log10','infix','log10(1000)','3'),
    ('extended_sec','infix','sec(0)','1'),
    ('extended_cosec','infix','cosec(pi/2)','1'),
    ('extended_csc','infix','csc(pi/2)','1'),
    ('extended_cot','infix','cot(pi/4)','1'),
    ('extended_versin','infix','versin(0)','0'),
    ('extended_vercos','infix','vercos(0)','2'),
    ('extended_coversin','infix','coversin(0)','1'),
    ('extended_covercos','infix','covercos(0)','1'),
    ('extended_haversin','infix','haversin(0)','0'),
    ('extended_havercos','infix','havercos(0)','1'),
    ('extended_hacoversin','infix','hacoversin(0)','1/2'),
    ('extended_hacovercos','infix','hacovercos(0)','1/2'),
    ('extended_asec','infix','asec(1)','0'),
    ('extended_acosec','infix','acosec(1)','1.570796326794896619231321691639751442098584699687552910487472296153908203143104499314'),
    ('extended_acsc','infix','acsc(1)','1.570796326794896619231321691639751442098584699687552910487472296153908203143104499314'),
    ('extended_acot','infix','acot(1)','0.785398163397448309615660845819875721049292349843776455243736148076954101571552249657'),
    ('extended_arcversin','infix','arcversin(0)','0'),
    ('extended_arcvercos','infix','arcvercos(2)','0'),
    ('extended_arccoversin','infix','arccoversin(1)','0'),
    ('extended_arccovercos','infix','arccovercos(1)','0'),
    ('extended_archaversin','infix','archaversin(0)','0'),
    ('extended_archavercos','infix','archavercos(1)','0'),
    ('extended_archacoversin','infix','archacoversin(0.5)','0'),
    ('extended_archacovercos','infix','archacovercos(0.5)','0'),
    ('extended_sech','infix','sech(0)','1'),
    ('extended_cosech','infix','cosech(ln(2))','4/3'),
    ('extended_csch','infix','csch(ln(2))','4/3'),
    ('extended_coth','infix','coth(ln(2))','5/3'),
    ('extended_asinh','infix','asinh(0)','0'),
    ('extended_acosh','infix','acosh(1)','0'),
    ('extended_atanh','infix','atanh(0)','0'),
    ('extended_asech','infix','asech(1)','0'),
    ('extended_acosech','infix','acosech(4/3)','0.693147180559945309417232121458176568075500134360255254120680009493393621969694715606'),
    ('extended_acsch','infix','acsch(4/3)','0.693147180559945309417232121458176568075500134360255254120680009493393621969694715606'),
    ('extended_acoth','infix','acoth(5/3)','0.693147180559945309417232121458176568075500134360255254120680009493393621969694715606'),
    ('extended_factorial','infix','factorial(20)','2432902008176640000'),
    ('extended_fact','infix','fact(10)','3628800'),
    ('extended_fibonacci','infix','fibonacci(20)','6765'),
    ('extended_fib','infix','fib(20)','6765'),
    ('extended_partition','infix','partition(10)','42'),
    ('extended_isqrt','infix','isqrt(99)','9'),
    ('extended_next_prime','infix','next_prime(100)','101'),
    ('extended_prev_prime','infix','prev_prime(100)','97'),
    ('extended_is_prime','infix','is_prime(101)','1'),
    ('extended_bit_length','infix','bit_length(1024)','11'),
    ('extended_bit_not','infix','bit_not(5)','2'),
    ('extended_gamma','infix','gamma(6)','120'),
    ('extended_lgamma','infix','lgamma(1)','0'),
    ('extended_gammainv','infix','gammainv(24)','5'),
    ('extended_zeta','infix','zeta(0)','-1/2'),
    ('extended_zetap','infix','zetap(-2)*(-4*pi^2)/zeta(3)','1'),
    ('extended_dilog','infix','dilog(0)','0'),
    ('extended_polylog1','infix','polylog1(0)','0'),
    ('extended_clausen2','infix','clausen2(pi)','0'),
    ('extended_erf','infix','erf(0)','0'),
    ('extended_erfc','infix','erfc(0)','1'),
    ('extended_erfinv','infix','erfinv(0)','0'),
    ('extended_erfcinv','infix','erfcinv(1)','0'),
    ('extended_normal_cdf','infix','normal_cdf(0)','1/2'),
    ('extended_lambert_w0','infix','lambert_w0(0)','0'),
    ('extended_productlog','infix','productlog(0)','0'),
    ('extended_lambert_wm1','infix','lambert_wm1(-1/e)','-1'),
    ('extended_pow10','infix','pow10(-3)','1/1000'),
    ('extended_add','infix','add(2,3)','5'),
    ('extended_sub','infix','sub(2,3)','-1'),
    ('extended_mul','infix','mul(2,3)','6'),
    ('extended_div','infix','div(2,3)','2/3'),
    ('extended_root','infix','root(81,4)','3'),
    ('extended_hypot','infix','hypot(3,4)','5'),
    ('extended_atan2','infix','atan2(0,1)','0'),
    ('extended_gcd','infix','gcd(48,18)','6'),
    ('extended_lcm','infix','lcm(12,18)','36'),
    ('extended_bit_and','infix','bit_and(6,3)','2'),
    ('extended_bit_or','infix','bit_or(6,3)','7'),
    ('extended_bit_xor','infix','bit_xor(6,3)','5'),
    ('extended_modinv','infix','modinv(3,11)','4'),
    ('extended_powmod','infix','powmod(2,10,17)','4'),
    ('extended_set_bit','infix','set_bit(0,8)','256'),
    ('extended_clear_bit','infix','clear_bit(511,8)','255'),
    ('extended_test_bit','infix','test_bit(256,8)','1'),
    ('extended_shl','infix','shl(3,4)','48'),
    ('extended_shr','infix','shr(48,4)','3'),
    ('extended_roundn','infix','roundn(12.346,2)','12.35'),
    ('extended_roundn_exact_tie','infix','roundn(2469/200,2)','12.35'),
    ('extended_rounds','infix','rounds(12345,3)','12300'),
    ('extended_ldexp','infix','ldexp(3,-2)','0.75'),
    ('extended_mul_pow10','infix','mul_pow10(1.25,3)','1250'),
    ('extended_beta','infix','beta(2,3)','1/12'),
    ('extended_logbeta','infix','logbeta(1,1)','0'),
    ('extended_binomial','infix','binomial(10,3)','120'),
    ('extended_gammainc_lower','infix','gammainc_lower(1,0)','0'),
    ('extended_gammainc_upper','infix','gammainc_upper(1,0)','1'),
    ('extended_gammainc_p','infix','gammainc_p(1,0)','0'),
    ('extended_gammainc_q','infix','gammainc_q(1,0)','1'),
    ('extended_zetah','infix','zetah(0,2)','-1.5'),
    ('extended_polylog','infix','polylog(2,0)','0'),
    ('extended_legendre_chi','infix','legendre_chi(2,0)','0'),
    ('extended_harmonic_poly','infix','harmonic_poly(3,1)','11/6'),
    ('extended_chebyshev_tn','infix','chebyshev_tn(3,2)','26'),
    ('extended_chebyshev_un','infix','chebyshev_un(3,2)','56'),
    ('extended_hermite_hn','infix','hermite_hn(3,2)','40'),
    ('extended_chebyshev_t','infix','chebyshev_t(3,2)','26'),
    ('extended_chebyshev_u','infix','chebyshev_u(3,2)','56'),
    ('extended_hermite','infix','hermite(3,2)','40'),
    ('extended_bessel_j','infix','bessel_j(0,0)','1'),
    ('extended_bessel_i','infix','bessel_i(0,0)','1'),
    ('extended_bessel_y','infix','bessel_y(-0.5,0)','0'),
    ('extended_struve_l','infix','struve_l(0,0)','0'),
    ('extended_struve_h','infix','struve_h(0,0)','0'),
    ('extended_lambert_wn','infix','lambert_wn(0,0)','0'),
    ('extended_lambert_s','infix','lambert_s(0,0.5,1,0,0,3)','0'),
    ('extended_beta_pdf','infix','beta_pdf(0.5,2,2)','1.5'),
    ('extended_logbeta_pdf','infix','logbeta_pdf(0.5,1,1)','0'),
    ('extended_lerch_phi','infix','lerch_phi(0,2,2)','1/4'),
    ('extended_appell_f1','infix','appell_f1(-1,2,3,4,0.1,0.2)','0.8'),
    ('extended_appell_f2','infix','appell_f2(-1,2,3,4,5,0.1,0.2)','0.83'),
    ('extended_appell_f3','infix','appell_f3(-1,-1,2,3,4,0.1,0.2)','0.806'),
    ('extended_appell_f4','infix','appell_f4(-1,2,4,5,0.01,0.04)','0.979'),
    ('extended_hypergeometric_pfq','infix','hypergeometric_pfq(1,0,0.5,2)','4'),
    ('extended_hypergeometric','infix','hypergeometric(1,0,0.5,2)','4'),
    ('extended_lauricella_f','infix','lauricella_f(1,1,1,0.5,1,0.25)','8/3'),
    ('extended_clausen','infix','clausen(2,pi)','0'),
    ('extended_digamma','infix','digamma(1)+@gamma','0'),
    ('extended_trigamma','infix','trigamma(1)*6/pi^2','1'),
    ('extended_tetragamma','infix','tetragamma(1)/(-2*zeta(3))','1'),
    ('extended_polygamma','infix','polygamma(1,1)*6/pi^2','1'),
    ('extended_qdigamma','infix','roundn(qdigamma(0.5,2)-qdigamma(0.5,1)-ln(2),30)','0'),
    ('extended_normal_pdf','infix','normal_pdf(0)*sqrt(2*pi)','1'),
    ('extended_normal_logpdf','infix','normal_logpdf(0)+ln(2*pi)/2','0'),
    ('extended_bessel_k','infix','bessel_k(0.5,2)*2*exp(2)/sqrt(pi)','1'),
    ('extended_lommel','infix','lommel_s(1,0,0)','0'),
    ('extended_zatahp','infix','zatahp(-2,1)-zetap(-2)','0'),
    ('extended_ei','infix','ei(1)+e1(-1)','0'),
    ('extended_li','infix','li(e)-ei(1)','0'),
    ('extended_postfix_factorial','infix','5!+3!','126'),
    ('extended_constant_multiply','infix','pi(2+3)/pi','5'),
    ('extended_complex_gamma','infix','gamma(1+i)*gamma(1-i)*sinh(pi)/pi','1'),
    ('extended_variable_empty','infix','hypergeometric_pfq(0,0,0)','1'),
    ('extended_lauricella_empty','infix','lauricella_f(1,2)','1'),
    ('extended_infinite_lambert_count','infix','lambert_s(0,0.5,1,0,0,inf)','0'),
    ('extended_rpn_powmod','rpn','=2 =10 =17 powmod','4'),
    ('extended_rpn_appell_f2','rpn','=-1 =2 =3 =4 =5 =0.1 =0.2 appell_f2','0.83'),
    ('extended_rpn_hypergeometric','rpn','=1 =0 =0.5 =2 hypergeometric_pfq:4','4'),
    ('extended_rpn_lauricella','rpn','=1 =1 =1 =0.5 =1 =0.25 lauricella_f:6','8/3'),
    ('extended_reject_integer_fraction','infix','factorial(1.5)',
     '1.3293403881791370204736256125058588870981620920917903461603558423896834634433'),
    ('extended_reject_integer_complex','reject','fibonacci(2+i)',''),
    ('extended_reject_integer_negative','reject','factorial(-1)',''),
    ('extended_reject_integer_large','reject','factorial(1000001)',''),
    ('extended_reject_order_fraction','reject','polygamma(0.5,1)',''),
    ('extended_reject_order_large','reject','clausen(65537,1)',''),
    ('extended_reject_negative_bit','reject','set_bit(0,-1)',''),
    ('extended_reject_bit_fraction','reject','test_bit(1,0.5)',''),
    ('extended_reject_shift_excess','reject','shl(1,262145)',''),
    ('extended_reject_round_zero_digits','reject','rounds(1,0)',''),
    ('extended_reject_hypergeometric_missing','reject','hypergeometric_pfq(2,0,0.5,1)',''),
    ('extended_reject_hypergeometric_fraction_count','reject','hypergeometric_pfq(0.5,0,1)',''),
    ('extended_reject_lauricella_unpaired','reject','lauricella_f(1,1,1)',''),
    ('extended_reject_too_many_fixed','reject','appell_f1(1,2,3,4,0,0,0)',''),
    ('extended_reject_missing_multivariate','reject','appell_f2(1,2,3)',''),
    ('extended_reject_trailing_comma','reject','gamma(1,)','')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Angular conventions, explicit conversions and DMS construction use the numerical calculator runner.
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('degree_sin','degrees','sin(30)','0.5'),
    ('degree_cos','degrees','cos(60)','0.5'),
    ('degree_tan','degrees','tan(45)','1'),
    ('degree_asin','degrees','asin(0.5)','30'),
    ('degree_acos','degrees','acos(0.5)','60'),
    ('degree_atan','degrees','atan(1)','45'),
    ('degree_atan2','degrees','atan2(1,-1)','135'),
    ('degree_phase','degrees','arg(-1+i)','135'),
    ('degree_sec','degrees','sec(60)','2'),
    ('degree_csc','degrees','csc(30)','2'),
    ('degree_cot','degrees','cot(45)','1'),
    ('degree_inverse_alias','degrees','arcsin(0.5)','30'),
    ('degree_versine','degrees','versin(60)','0.5'),
    ('degree_arcversine','degrees','arcversin(0.5)','60'),
    ('degree_haversine','degrees','haversin(60)','0.25'),
    ('degree_archaversine','degrees','archaversin(0.25)','60'),
    ('degree_nested','degrees','sin(asin(0.25))','0.25'),
    ('degree_hyperbolic','degrees','sinh(ln(2))','0.75'),
    ('degree_normalized_sinc','degrees','sinc(1)','0'),
    ('degree_clausen2','degrees','clausen2(180)','0'),
    ('degree_clausen','degrees','clausen(2,180)','0'),
    ('degree_complex','degrees','sin(30+60i)-sin(radians(30+60i)*180/pi)','0'),
    ('explicit_degrees','infix','degrees(pi/6)','30'),
    ('explicit_radians','infix','radians(180)/pi','1'),
    ('explicit_conventions','degrees','degrees(radians(60))','60'),
    ('dms_degrees','degrees','dms(12,30,0)','12.5'),
    ('dms_negative','degrees','dms(-12,30,0)','-12.5'),
    ('dms_subdegree','degrees','-dms(0,30,0)','-0.5'),
    ('dms_negative_zero_component','degrees','dms(-0.0,30,0)','-0.5'),
    ('dms_radians','infix','dms(30,0,0)/pi','1/6'),
    ('dms_trig_degrees','degrees','sin(dms(30,0,0))','0.5'),
    ('dms_trig_radians','infix','sin(dms(30,0,0))','0.5'),
    ('rpn_degrees_sin','rpn_degrees','=30 sin','0.5'),
    ('rpn_degrees_asin','rpn_degrees','=0.5 asin','30'),
    ('rpn_degrees_atan2','rpn_degrees','=1 =-1 atan2','135'),
    ('rpn_degrees_dms','rpn_degrees','=12 =30 =0 dms','12.5'),
    ('rpn_radians_dms','rpn','=30 =0 =0 dms =pi /','1/6'),
    ('reject_dms_fractional_degrees','reject','dms(12.5,0,0)',''),
    ('reject_dms_fractional_minutes','reject','dms(12,0.5,0)',''),
    ('reject_dms_negative_minutes','reject','dms(12,-1,0)',''),
    ('reject_dms_minutes_sixty','reject','dms(12,60,0)',''),
    ('reject_dms_negative_seconds','reject','dms(12,0,-1)',''),
    ('reject_dms_seconds_sixty','reject','dms(12,0,60)',''),
    ('reject_dms_complex','reject','dms(12,0,i)','')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

CREATE TABLE IF NOT EXISTS calculator_angle_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 6 CHECK (precision BETWEEN 0 AND 78913),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.angles','tools/mars_calc/tests/test_calc_angles.c','tests.run_calc_angles_tests','calculator_angle_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
-- Rational-radian transcripts were independently calculated at 1024-bit MPFR precision from 120/pi and 300/pi.
INSERT INTO calculator_angle_cases(name,operation,input,expected,precision) VALUES
    ('zero','degrees:6','0','0°00′00″','77'),
    ('negative_zero','degrees:6','-0.0','-0°00′00″','77'),
    ('integer','degrees:6','12','12°00′00″','77'),
    ('half','degrees:6','12.5','12°30′00″','77'),
    ('two_thirds_degrees','degrees:6','2/3','0°40′00″','77'),
    ('two_thirds_degrees_glyph','degrees:6','⅔','0°40′00″','77'),
    ('two_thirds_degrees_stacked','degrees:6','²⁄₃','0°40′00″','77'),
    ('two_thirds_degrees_negative','degrees:6','-2/3','-0°40′00″','77'),
    ('mixed_thirds_degrees','degrees:6','1⅔','1°40′00″','77'),
    ('negative','degrees:6','-12.5','-12°30′00″','77'),
    ('subdegree','degrees:6','-0.5','-0°30′00″','77'),
    ('fractional_seconds','degrees:6','dms(12,34,56.789)','12°34′56.789″','77'),
    ('radian_thirty','radians:6','30','1718°52′24.187413″','77'),
    ('two_thirds_radians','radians:6','2/3','38°11′49.870831″','77'),
    ('two_thirds_radians_glyph','radians:6','⅔','38°11′49.870831″','77'),
    ('two_thirds_radians_stacked','radians:6','²⁄₃','38°11′49.870831″','77'),
    ('two_thirds_radians_negative','radians:6','-2/3','-38°11′49.870831″','77'),
    ('mixed_thirds_radians','radians:6','1⅔','95°29′34.677078″','77'),
    ('two_thirds_radians_30_places','radians:30','2/3','38°11′49.870831397570104315571553852409″','77'),
    ('two_thirds_radians_71_places','radians:71','2/3','38°11′49.87083139757010431557155385240879777313391975437171798458526688683315597″','77'),
    ('radian_negative','radians:6','-30','-1718°52′24.187413″','77'),
    ('radian_dms','radians:6','dms(12,34,56.789)','12°34′56.789″','77'),
    ('radian_pi','radians:6','pi','180°00′00″','77'),
    ('radian_half_pi','radians:6','pi/2','90°00′00″','77'),
    ('radian_sixth_pi','radians:6','pi/6','30°00′00″','77'),
    ('two_thirds_pi_radians','radians:6','2*pi/3','120°00′00″','77'),
    ('radian_negative_pi','radians:6','-pi/2','-90°00′00″','77'),
    ('radian_zero','radians:6','0','0°00′00″','77'),
    ('radian_negative_zero','radians:6','-0.0','-0°00′00″','77'),
    ('radian_complex','radians:6','1+i','','77'),
    ('seconds_carry','degrees:3','1+2/60+59.9996/3600','1°03′00″','77'),
    ('minutes_carry','degrees:0','12+59/60+59.6/3600','13°00′00″','77'),
    ('full_turn_carry','degrees:6','359+59/60+59.9999996/3600','360°00′00″','77'),
    ('negative_carry','degrees:0','-(12+59/60+59.6/3600)','-13°00′00″','77'),
    ('fractional_third','degrees:6','dms(0,0,1/3)','0°00′00.333333″','77'),
    ('many_digits','degrees:30','dms(0,0,12345678901234567890123456789/1000000000000000000000000000)','0°00′12.345678901234567890123456789″','77'),
    ('large_degrees','degrees:6','1000000000000000000000000+0.5','1000000000000000000000000°30′00″','77'),
    ('complex','degrees:6','1+i','','77')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,
    precision=excluded.precision;

INSERT INTO calculator_preferences_cases(name,operation,input,expected) VALUES
    ('degree_dms','preferences','angle=degrees
display=dms
','1 320 5 1'),
    ('angle_display_defaults','preferences','angle=unknown
display=unknown
','1 320 5 0'),
    ('angle_display_duplicates','preferences','angle=degrees
display=dms
angle=radians
display=decimal
','1 320 5 0')
ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;

-- Exact cardinal values and poles in degree mode must not inherit radian rounding residuals.
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('quadrant_sin_0','exact_degrees','sin(0)','0/2'),
    ('quadrant_sin_1','exact_degrees','sin(90)','2/2'),
    ('quadrant_sin_2','exact_degrees','sin(180)','0/2'),
    ('quadrant_sin_3','exact_degrees','sin(270)','-2/2'),
    ('quadrant_cos_0','exact_degrees','cos(0)','2/2'),
    ('quadrant_cos_1','exact_degrees','cos(90)','0/2'),
    ('quadrant_cos_2','exact_degrees','cos(180)','-2/2'),
    ('quadrant_cos_3','exact_degrees','cos(270)','0/2'),
    ('quadrant_tan_0','exact_degrees','tan(0)','0/2'),
    ('quadrant_tan_1','reject_degrees','tan(90)',''),
    ('quadrant_tan_2','exact_degrees','tan(180)','0/2'),
    ('quadrant_tan_3','reject_degrees','tan(270)',''),
    ('quadrant_sec_0','exact_degrees','sec(0)','2/2'),
    ('quadrant_sec_1','reject_degrees','sec(90)',''),
    ('quadrant_sec_2','exact_degrees','sec(180)','-2/2'),
    ('quadrant_sec_3','reject_degrees','sec(270)',''),
    ('quadrant_cosec_0','reject_degrees','cosec(0)',''),
    ('quadrant_cosec_1','exact_degrees','cosec(90)','2/2'),
    ('quadrant_cosec_2','reject_degrees','cosec(180)',''),
    ('quadrant_cosec_3','exact_degrees','cosec(270)','-2/2'),
    ('quadrant_cot_0','reject_degrees','cot(0)',''),
    ('quadrant_cot_1','exact_degrees','cot(90)','0/2'),
    ('quadrant_cot_2','reject_degrees','cot(180)',''),
    ('quadrant_cot_3','exact_degrees','cot(270)','0/2'),
    ('quadrant_versin_0','exact_degrees','versin(0)','0/2'),
    ('quadrant_versin_1','exact_degrees','versin(90)','2/2'),
    ('quadrant_versin_2','exact_degrees','versin(180)','4/2'),
    ('quadrant_versin_3','exact_degrees','versin(270)','2/2'),
    ('quadrant_vercos_0','exact_degrees','vercos(0)','4/2'),
    ('quadrant_vercos_1','exact_degrees','vercos(90)','2/2'),
    ('quadrant_vercos_2','exact_degrees','vercos(180)','0/2'),
    ('quadrant_vercos_3','exact_degrees','vercos(270)','2/2'),
    ('quadrant_coversin_0','exact_degrees','coversin(0)','2/2'),
    ('quadrant_coversin_1','exact_degrees','coversin(90)','0/2'),
    ('quadrant_coversin_2','exact_degrees','coversin(180)','2/2'),
    ('quadrant_coversin_3','exact_degrees','coversin(270)','4/2'),
    ('quadrant_covercos_0','exact_degrees','covercos(0)','2/2'),
    ('quadrant_covercos_1','exact_degrees','covercos(90)','4/2'),
    ('quadrant_covercos_2','exact_degrees','covercos(180)','2/2'),
    ('quadrant_covercos_3','exact_degrees','covercos(270)','0/2'),
    ('quadrant_haversin_0','exact_degrees','haversin(0)','0/2'),
    ('quadrant_haversin_1','exact_degrees','haversin(90)','1/2'),
    ('quadrant_haversin_2','exact_degrees','haversin(180)','2/2'),
    ('quadrant_haversin_3','exact_degrees','haversin(270)','1/2'),
    ('quadrant_havercos_0','exact_degrees','havercos(0)','2/2'),
    ('quadrant_havercos_1','exact_degrees','havercos(90)','1/2'),
    ('quadrant_havercos_2','exact_degrees','havercos(180)','0/2'),
    ('quadrant_havercos_3','exact_degrees','havercos(270)','1/2'),
    ('quadrant_hacoversin_0','exact_degrees','hacoversin(0)','1/2'),
    ('quadrant_hacoversin_1','exact_degrees','hacoversin(90)','0/2'),
    ('quadrant_hacoversin_2','exact_degrees','hacoversin(180)','1/2'),
    ('quadrant_hacoversin_3','exact_degrees','hacoversin(270)','2/2'),
    ('quadrant_hacovercos_0','exact_degrees','hacovercos(0)','1/2'),
    ('quadrant_hacovercos_1','exact_degrees','hacovercos(90)','2/2'),
    ('quadrant_hacovercos_2','exact_degrees','hacovercos(180)','1/2'),
    ('quadrant_hacovercos_3','exact_degrees','hacovercos(270)','0/2'),
    ('quadrant_negative','exact_degrees','sin(-90)','-1'),
    ('quadrant_multiple_turns','exact_degrees','cos(999999999999999999999999999999999999999999999999999999999999999999999999990)','0')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Scientific notation from EE entry retains the exponent sign through evaluation in both modes.
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('ee_negative_exponent','infix','1e-122*1e122','1'),
    ('ee_upper_positive_exponent','infix','1E+122/1e122','1'),
    ('ee_rpn_negative_exponent','rpn','=1e-122 =1e122 *','1'),
    ('ee_infix_exponent_in_expression','infix','2+1e-122*1e122','3')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Gamma continuation: independent half-integer values, complex reflection and recurrence, and both entry modes.
INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('factorial_half','infix','0.5!*2/sqrt(pi)','1'),
    ('factorial_negative_half','infix','(-0.5)!/sqrt(pi)','1'),
    ('factorial_negative_three_halves','infix','(-1.5)!/(-2*sqrt(pi))','1'),
    ('factorial_alias_half','infix','fact(0.5)*2/sqrt(pi)','1'),
    ('factorial_complex_reflection','infix','factorial(2i)*factorial(-2i)*sinh(2*pi)/(2*pi)','1'),
    ('factorial_complex_recurrence','infix','factorial(1+2i)/((1+2i)*factorial(2i))','1'),
    ('factorial_rpn_half','rpn','=0.5 factorial =2 * =pi sqrt /','1'),
    ('factorial_rpn_negative_half','rpn','=-0.5 fact =pi sqrt /','1'),
    ('factorial_answer_half','answer:factorial','0.5',
     '0.8862269254527580136490837416705725913987747280611935641069038949264556422955'),
    ('factorial_zero','exact','0!','1'),
    ('factorial_negative_zero','exact','(-0)!','1'),
    ('factorial_postfix_pole','reject','(-1)!',''),
    ('factorial_alias_pole','reject','fact(-2)',''),
    ('factorial_infinity','reject','factorial(inf)',''),
    ('factorial_nan','reject','factorial(nan)','')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Actual keypad area, previous left/upper arrangement, and expected responsive placement.
CREATE TABLE IF NOT EXISTS calculator_layout_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL DEFAULT 'layout',
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 77 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.layout','tools/mars_calc/tests/test_calculator.c','tests.test_calculator_layout',
     'calculator_layout_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_layout_cases(name,input,expected) VALUES
    ('empty','0 0 0 0','0 0'),
    ('compact','612 480 0 0','0 0'),
    ('side','760 480 0 0','1 0'),
    ('bottom','612 550 0 0','0 1'),
    ('two_side','840 480 0 0','2 0'),
    ('two_bottom','616 620 0 0','0 2'),
    ('mixed','740 570 0 0','1 1'),
    ('minimum_mixed','692 534 0 0','1 1'),
    ('just_below','691 533 0 0','0 0'),
    ('minimum_two_side','792 474 0 0','2 0'),
    ('minimum_two_bottom','592 594 0 0','0 2'),
    ('balanced_initial','830 760 0 0','2 2'),
    ('balanced_retained','830 760 2 1','2 2'),
    ('old_plan_no_longer_fits','616 620 2 0','0 2'),
    ('shrink','604 474 2 0','0 0'),
    ('more_functions_first','840 480 0 1','2 0'),
    ('expanded_display','840 362 2 0','0 0'),
    ('invalid_previous','740 570 4 4','1 1'),
    ('large_area','4294967295 4294967295 0 0','2 2'),
    ('constants_side','960 480 0 0','3 0'),
    ('constants_below','612 680 0 0','0 3'),
    ('constants_mixed_tall','740 620 0 0','1 2'),
    ('constants_mixed_wide','840 560 0 0','2 1'),
    ('probability_wide','1060 480 0 0','4 0'),
    ('probability_tall','612 800 0 0','0 5'),
    ('probability_mixed','740 680 0 0','1 3'),
    ('probability_square','840 620 0 0','2 2'),
    ('probability_balanced_retained','1060 650 4 0','4 0')
ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;

INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('bell_density_origin','infix','normal_pdf(0)*sqrt(2*pi)','1'),
    ('bell_density_nonzero','infix','normal_pdf(2)/normal_pdf(0)*exp(2)','1'),
    ('bell_cumulative_origin','infix','normal_cdf(0)','0.5'),
    ('bell_quantile_origin','infix','normal_inv(0.5)','0'),
    ('bell_quantile_lower','infix','normal_inv(normal_cdf(-3))','-3'),
    ('bell_quantile_upper','infix','normal_inv(normal_cdf(1))','1'),
    ('bell_quantile_small_tail','infix','normal_cdf(normal_inv(1e-100))/1e-100','1'),
    ('bell_quantile_upper_tail','infix','normal_inv(1-1/10^40)+normal_inv(1/10^40)','0'),
    ('bell_quantile_alias','infix','normal_quantile(normal_cdf(0.75))','0.75'),
    ('bell_quantile_reject_low','reject','normal_inv(-0.1)',''),
    ('bell_quantile_reject_high','reject','normal_inv(1.1)',''),
    ('bell_quantile_reject_complex','reject','normal_inv(0.5+i)',''),
    ('bell_quantile_infinite_low','reject','normal_inv(0)',''),
    ('bell_quantile_infinite_high','reject','normal_inv(1)',''),
    ('bell_cumulative_tails','infix','normal_cdf(-8)+normal_cdf(8)','1'),
    ('bell_inverse_erf','infix','erfinv(erf(0.375))','0.375'),
    ('bell_inverse_erfc','infix','erfcinv(erfc(0.375))','0.375'),
    ('rpn_bell_density','rpn','=0 normal_pdf =2 =pi * sqrt *','1'),
    ('rpn_bell_cumulative','rpn','=0 normal_cdf','0.5'),
    ('rpn_bell_quantile_origin','rpn','=0.5 normal_inv','0'),
    ('rpn_bell_quantile_nonzero','rpn','=1 normal_cdf normal_inv','1'),
    ('xexp_zero','infix','xexp(0)','0'),
    ('xexp_positive','infix','xexp(2)/(2*exp(2))','1'),
    ('xexp_negative','infix','xexp(-2)/(-2*exp(-2))','1'),
    ('xexp_complex','infix','xexp(i)/(i*exp(i))','1'),
    ('lambert_principal_roundtrip','infix','lambert_w0(xexp(2))','2'),
    ('lambert_negative_principal_roundtrip','infix','lambert_w0(xexp(-0.5))','-0.5'),
    ('lambert_lower_roundtrip','infix','lambert_wm1(xexp(-2))','-2'),
    ('lambert_principal_complex_roundtrip','infix','lambert_w0(xexp(0.25+0.5i))','0.25+0.5i'),
    ('rpn_xexp_principal_roundtrip','rpn','=2 xexp lambert_w0','2'),
    ('rpn_xexp_lower_roundtrip','rpn','=-2 xexp lambert_wm1','-2')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

-- Decimal powers accept continuous real and complex exponents, independently of angular display units.
INSERT INTO calculator_cases(name,operation,input,expected,precision) VALUES
    ('pow10_fractional','infix','pow10(0.5)-sqrt(10)','0',77),
    ('pow10_negative_fractional','infix','pow10(-0.5)*sqrt(10)','1',77),
    ('pow10_imaginary','infix','pow10(i)-cos(ln(10))-i*sin(ln(10))','0',77),
    ('pow10_mixed_complex','infix','pow10(1+i)-10*cos(ln(10))-10i*sin(ln(10))','0',77),
    ('pow10_conjugate','infix','pow10(-i)-cos(ln(10))+i*sin(ln(10))','0',77),
    ('pow10_complex_negative_real','infix','pow10(-1+2i)-(cos(2*ln(10))+i*sin(2*ln(10)))/10','0',77),
    ('pow10_complex_zero_imaginary','infix','pow10(0.5+0i)-sqrt(10)','0',77),
    ('pow10_rpn_complex','rpn','=i pow10 =cos(ln(10))+i*sin(ln(10)) -','0',77),
    ('pow10_rpn_fractional','rpn','=0.5 pow10 =sqrt(10) -','0',77),
    ('pow10_rpn_degrees','rpn_degrees','=i*pi/ln(10) pow10','-1',77),
    ('pow10_degrees','degrees','pow10(i*pi/ln(10))','-1',77),
    ('pow10_zero','infix','pow10(0)','1',77),
    ('pow10_positive_integer','infix','pow10(3)','1000',77),
    ('pow10_negative_integer','infix','pow10(-3)','0.001',77),
    ('pow10_complex_high_precision','infix','(pow10(0.5+i)-sqrt(10)*(cos(ln(10))+i*sin(ln(10))))*1e80','0',160),
    ('pow10_reject_excessive_real','reject','pow10(1000001)','',77),
    ('pow10_reject_excessive_imaginary','reject','pow10(1000001i)','',77)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,
    precision=excluded.precision;

INSERT INTO calculator_cases(name,operation,input,expected,precision) VALUES
    ('sgn_complex','infix','sgn(3+4i)','0.6+0.8i',77),
    ('sgn_complex_negative','infix','sgn(-3-4i)','-0.6-0.8i',77),
    ('sgn_imaginary','infix','sgn(-2i)','-i',77),
    ('sgn_complex_zero','infix','sgn(0+0i)','0',77),
    ('sgn_complex_rpn','rpn','=3+4i sgn','0.6+0.8i',77),
    ('sgn_complex_answer','answer:sgn','3+4i','0.6+0.8i',77),
    ('sgn_complex_degrees','degrees','sgn(3+4i)','0.6+0.8i',77),
    ('sgn_complex_alias','infix','sign(3-4i)','0.6-0.8i',77),
    ('sgn_complex_unit_high_precision','infix','(abs(sgn(1+i))-1)*1e80','0',160),
    ('sgn_complex_large','infix','sgn(3e10000+4e10000i)','0.6+0.8i',77),
    ('sgn_complex_small','infix','sgn(3e-10000+4e-10000i)','0.6+0.8i',77)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,
    precision=excluded.precision;

INSERT INTO calculator_cases(name,operation,input,expected) VALUES
    ('binomial_half_two_infix','exact','binomial(1/2,2)','-1/8'),
    ('binomial_half_two_rpn','rpn_exact','=1/2 =2 binomial','-1/8'),
    ('binomial_negative_half','exact','binomial(-1/2,3)','-5/16'),
    ('binomial_negative_integer','exact','binomial(-4,3)','-20'),
    ('binomial_complex','infix','binomial(1+2i,2)','-2+i')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO calculator_cases(name,operation,input,expected) VALUES ('binomial_pi_infix','infix','binomial(pi,3)','1.28010813070188846598302147233865792744642152381882457614239652662698221046341805096957507868857727225372339887947196723934537708422511616903004332278779291766050606072363546502860494959677063109347242820223917914802662343742462909311780805935593583288604778681218295660306460255641897819730690150322516608483551283621412268887880681187608048514873127088212597'),('binomial_pi_rpn','rpn','=pi =3 binomial','1.28010813070188846598302147233865792744642152381882457614239652662698221046341805096957507868857727225372339887947196723934537708422511616903004332278779291766050606072363546502860494959677063109347242820223917914802662343742462909311780805935593583288604778681218295660306460255641897819730690150322516608483551283621412268887880681187608048514873127088212597') ON CONFLICT(name) DO UPDATE SET expected=excluded.expected;

-- Phone reflow chooses columns from the actual available width and measured key minimum.
CREATE TABLE IF NOT EXISTS calculator_phone_layout_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL DEFAULT 'phone_layout',
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 77 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('calculator.phone_layout','tools/mars_calc/tests/test_calculator.c','tests.test_calculator_phone_layout',
     'calculator_phone_layout_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO calculator_phone_layout_cases(name,input,expected) VALUES
    ('portrait_small','320 44','6'),
    ('portrait_phone','369 44','6'),
    ('below_landscape_minimum','571 44','6'),
    ('exact_landscape_minimum','572 44','12'),
    ('landscape_phone','720 50','12'),
    ('large_keys_do_not_fit','720 60','6'),
    ('landscape_wide','944 60','12'),
    ('unknown_key_width','1024 0','6'),
    ('large_width_does_not_overflow','4294967295 4294967295','6')
ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
