-- Independent ascending-coefficient expectations; ownership, cancellation and precision fixtures remain in C.
CREATE TABLE IF NOT EXISTS polynomial_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 53 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('polynomial.arithmetic','tests/polynomial/test_polynomial.c','tests.test_polynomial_arithmetic','polynomial_cases','arithmetic'),
    ('polynomial.evaluation','tests/polynomial/test_polynomial.c','tests.test_polynomial_evaluation','polynomial_cases','evaluation'),
    ('polynomial.interpolation','tests/polynomial/test_polynomial.c','tests.test_polynomial_interpolation','polynomial_cases','interpolation')
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO polynomial_cases(name,operation,input,expected) VALUES
    ('add_rational','arithmetic','["add",["1/2","2","3"],["1/3","-2"]]','["5/6","0","3"]'),
    ('subtract_self','arithmetic','["sub",["1","2","3"],["1","2","3"]]','[]'),
    ('multiply_exact','arithmetic','["mul",["-1","1"],["1","1"]]','["-1","0","1"]'),
    ('multiply_zero','arithmetic','["mul",[],["1","2"]]','[]'),
    ('multiply_complex','arithmetic','["mul",["i","1"],["-i","1"]]','["1","0","1"]'),
    ('scale_rational','arithmetic','["scale",["3","6"],["1/3"]]','["1","2"]'),
    ('cube_binomial','arithmetic','["pow",["1","1"],["3"]]','["1","3","3","1"]'),
    ('zero_power_zero','arithmetic','["pow",[],["0"]]','["1"]'),
    ('derivative_cubic','arithmetic','["derivative",["7","-2","3/2","4"],[]]','["-2","3","12"]'),
    ('derivative_constant','arithmetic','["derivative",["7"],[]]','[]'),
    ('integral_rational','arithmetic','["integral",["1","1","1"],["-3"]]','["-3","1","1/2","1/3"]'),
    ('quotient_nonmonic','arithmetic','["quotient",["1","0","3"],["1","2"]]','["-3/4","3/2"]'),
    ('remainder_nonmonic','arithmetic','["remainder",["1","0","3"],["1","2"]]','["7/4"]'),
    ('quotient_lower_degree','arithmetic','["quotient",["2"],["1","2"]]','[]'),
    ('remainder_lower_degree','arithmetic','["remainder",["2"],["1","2"]]','["2"]'),
    ('divide_constant','arithmetic','["quotient",["2","4","6"],["2"]]','["1","2","3"]'),
    ('zero_remainder_constant','arithmetic','["remainder",["2","4","6"],["2"]]','[]'),
    ('horner_integer','evaluation','[["1","2","3"],"2"]','["17","14"]'),
    ('horner_rational','evaluation','[["1/2","1/3","1/4"],"2/3"]','["5/6","2/3"]'),
    ('horner_complex','evaluation','[["1","2","3"],"i"]','["-2+2i","2+6i"]'),
    ('horner_zero','evaluation','[[],"i"]','["0","0"]'),
    ('horner_constant','evaluation','[["7"],"3"]','["7","0"]'),
    ('interpolate_square','interpolation','[["1","2","3"],["1","4","9"]]','["0","0","1"]'),
    ('interpolate_trailing_zero','interpolation','[["0","1","2"],["1","0","0"]]','["1","-3/2","1/2"]'),
    ('interpolate_zero','interpolation','[["0","1","2"],["0","0","0"]]','[]'),
    ('interpolate_single','interpolation','[["3"],["7/4"]]','["7/4"]'),
    ('interpolate_empty','interpolation','[[],[]]','[]'),
    ('interpolate_rational','interpolation','[["1/2","3/2"],["1/3","2/3"]]','["1/6","1/3"]'),
    ('interpolate_complex','interpolation','[["0","i","1"],["1","i","3"]]','["1","1","1"]')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
