-- matrix regression inputs and expectations. Checking logic remains in the module's C tests.

CREATE TABLE IF NOT EXISTS matrix_indexed_zeta_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 50 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('matrix.indexed_zeta','tests/matrix/test_matrix_functions.c','test_mat_special_unary_extensions',
     'matrix_indexed_zeta_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO matrix_indexed_zeta_cases(name,operation,input,expected,precision) VALUES
    ('first_zero','1','0','ok',50), ('lower_zero','-1','0','ok',50), ('zero_jordan','1','0','jordan',50)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

CREATE TABLE IF NOT EXISTS matrix_inverse_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 50 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
-- Move function-pair cases into ordinary special-function coverage without losing selections or timing evidence.
UPDATE test_catalogue
SET source = 'tests/matrix/test_matrix_functions.c',
    path = 'test_mat_special_unary_extensions' || substr(path, 31),
    parent = 'test_mat_special_unary_extensions'
WHERE source = 'tests/matrix/test_matrix_invfuncs.c' AND path LIKE 'tests.run_matrix_inverse_tests.%';
UPDATE test_selection
SET source = 'tests/matrix/test_matrix_functions.c',
    path = 'test_mat_special_unary_extensions' || substr(path, 31)
WHERE source = 'tests/matrix/test_matrix_invfuncs.c' AND path LIKE 'tests.run_matrix_inverse_tests.%';
UPDATE test_result
SET source = 'tests/matrix/test_matrix_functions.c',
    path = 'test_mat_special_unary_extensions' || substr(path, 31)
WHERE source = 'tests/matrix/test_matrix_invfuncs.c' AND path LIKE 'tests.run_matrix_inverse_tests.%';
UPDATE test_case_statistics
SET source = 'tests/matrix/test_matrix_functions.c',
    path = 'test_mat_special_unary_extensions' || substr(path, 31)
WHERE source = 'tests/matrix/test_matrix_invfuncs.c' AND path LIKE 'tests.run_matrix_inverse_tests.%';
UPDATE test_timing_window
SET source = 'tests/matrix/test_matrix_functions.c',
    path = 'test_mat_special_unary_extensions' || substr(path, 31)
WHERE source = 'tests/matrix/test_matrix_invfuncs.c' AND path LIKE 'tests.run_matrix_inverse_tests.%';

INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('matrix.inverse','tests/matrix/test_matrix_functions.c','test_mat_special_unary_extensions',
     'matrix_inverse_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO matrix_inverse_cases(name,operation,input,expected,precision) VALUES
    ('gamma_lower_diagonal','18:0','0.5','ok',105),
    ('gamma_lower_similarity','18:1','0.5','ok',105),
    ('gamma_lower_jordan','18:2','0.5','ok',105),
    ('gamma_lower_complex','18:1','0.5+0.125i','ok',50),
    ('gamma_lower_nonsquare','18:3','0.5','NULL',50),
    ('loggamma_lower_diagonal','19:0','0.5','ok',105),
    ('loggamma_lower_similarity','19:1','0.5','ok',105),
    ('loggamma_lower_jordan','19:2','0.5','ok',105),
    ('loggamma_lower_complex','19:1','0.5+0.125i','ok',50),
    ('loggamma_lower_nonsquare','19:3','0.5','NULL',50),
    ('zetainv_diagonal','0:0','2','ok',50),
    ('zetainv_similarity','0:1','2','ok',50),
    ('zetainv_nonsquare','0:3','2','NULL',50),
    ('digammainv_diagonal','1:0','2','ok',50),
    ('digammainv_similarity','1:1','2','ok',50),
    ('digammainv_nonsquare','1:3','2','NULL',50),
    ('trigammainv_diagonal','2:0','2','ok',50),
    ('trigammainv_similarity','2:1','2','ok',50),
    ('trigammainv_nonsquare','2:3','2','NULL',50),
    ('tetragammainv_diagonal','3:0','2','ok',50),
    ('tetragammainv_similarity','3:1','2','ok',50),
    ('tetragammainv_nonsquare','3:3','2','NULL',50),
    ('E1inv_diagonal','4:0','2','ok',50),
    ('E1inv_similarity','4:1','2','ok',50),
    ('E1inv_nonsquare','4:3','2','NULL',50),
    ('Eiinv_diagonal','5:0','2','ok',50),
    ('Eiinv_similarity','5:1','2','ok',50),
    ('Eiinv_nonsquare','5:3','2','NULL',50),
    ('Liinv_diagonal','6:0','2','ok',50),
    ('Liinv_similarity','6:1','2','ok',50),
    ('Liinv_nonsquare','6:3','2','NULL',50),
    ('diloginv_diagonal','7:0','-0.5','ok',50),
    ('diloginv_similarity','7:1','-0.5','ok',50),
    ('diloginv_nonsquare','7:3','-0.5','NULL',50),
    ('polylog1inv_diagonal','8:0','0.5','ok',50),
    ('polylog1inv_similarity','8:1','0.5','ok',50),
    ('polylog1inv_nonsquare','8:3','0.5','NULL',50),
    ('lgammainv_diagonal','9:0','2','ok',50),
    ('lgammainv_similarity','9:1','2','ok',50),
    ('lgammainv_nonsquare','9:3','2','NULL',50),
    ('factorialinv_diagonal','10:0','2','ok',50),
    ('factorialinv_similarity','10:1','2','ok',50),
    ('factorialinv_nonsquare','10:3','2','NULL',50),
    ('normal_pdfinv_diagonal','11:0','2','ok',50),
    ('normal_pdfinv_similarity','11:1','2','ok',50),
    ('normal_pdfinv_nonsquare','11:3','2','NULL',50),
    ('normal_logpdfinv_diagonal','12:0','2','ok',50),
    ('normal_logpdfinv_similarity','12:1','2','ok',50),
    ('normal_logpdfinv_nonsquare','12:3','2','NULL',50),
    ('sincinv_diagonal','13:0','0.5','ok',50),
    ('sincinv_similarity','13:1','0.5','ok',50),
    ('sincinv_nonsquare','13:3','0.5','NULL',50),
    ('clausen2inv_diagonal','14:0','0.5','ok',50),
    ('clausen2inv_similarity','14:1','0.5','ok',50),
    ('clausen2inv_nonsquare','14:3','0.5','NULL',50),
    ('zetapinv_diagonal','15:0','2','ok',50),
    ('zetapinv_similarity','15:1','2','ok',50),
    ('zetapinv_nonsquare','15:3','2','NULL',50),
    ('zetahinv_s_diagonal','16:0','2;1.5','ok',50),
    ('zetahinv_s_similarity','16:1','2;1.5','ok',50),
    ('zetahinv_s_nonsquare','16:3','2;1.5','NULL',50),
    ('zetahinv_a_diagonal','17:0','1.5;2','ok',50),
    ('zetahinv_a_similarity','17:1','1.5;2','ok',50),
    ('zetahinv_a_nonsquare','17:3','1.5;2','NULL',50),
    ('digammainv_jordan','1:2','2','ok',50)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
CREATE TABLE IF NOT EXISTS matrix_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 32 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))
) WITHOUT ROWID;
CREATE INDEX IF NOT EXISTS matrix_cases_operation ON matrix_cases(operation, name);

INSERT OR IGNORE INTO matrix_cases(name, operation, input, expected) VALUES ('identity_determinant', 'determinant', '(1,0;0,1)', '1');

INSERT OR IGNORE INTO matrix_cases(name, operation, input, expected) VALUES ('two_by_two_determinant', 'determinant', '(1,2;3,4)', '-2');

INSERT INTO test_case_runner(module, source, parent, table_name, operation) VALUES (
    'matrix', 'tests/matrix/test_matrix.c', 'tests.test_matrix_database_cases', 'matrix_cases', 'determinant')
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name, operation=excluded.operation;

INSERT INTO test_case_runner(module, source, parent, table_name, operation) VALUES (
    'matrix.appell_family', 'tests/matrix/test_matrix_appell.c', 'tests.run_matrix_appell_tests',
    'matrix_cases', 'appell_family')
ON CONFLICT(module) DO UPDATE SET source=excluded.source, parent=excluded.parent,
    table_name=excluded.table_name, operation=excluded.operation;

INSERT OR IGNORE INTO matrix_cases(name, operation, input, expected, precision)
WITH families(family, parameters, factor) AS (
    VALUES (1, '1,1,1,2', '3/64'), (2, '1,1,1,1,1', '3/32'),
           (3, '1,1,1,1,2', '3/64'), (4, '1,1,1,1', '3/32')
)
SELECT 'appell_F' || family || '_nilpotent', 'appell_family',
    family || '##' || parameters || '##(0,1/16;0,0)##(0,1/32;0,0)',
    '1##' || factor || '##0##1', 80 FROM families;

INSERT INTO matrix_cases(name, operation, input, expected, precision) VALUES
    ('appell_F2_diagonal', 'appell_family', '2##1,1,1,1,1##(1/16,0;0,1/32)##(1/32,0;0,1/64)',
     '32/29##0##0##64/61', 80),
    ('appell_F3_diagonal', 'appell_family', '3##1,1,1,1,2##(1/16,0;0,1/32)##(1/32,0;0,1/64)',
     '-ln((1-1/16)*(1-1/32))/(1/16+1/32-1/512)##0##0##-ln((1-1/32)*(1-1/64))/(1/32+1/64-1/2048)', 80),
    ('appell_F4_diagonal', 'appell_family', '4##1,1,1,1##(1/16,0;0,1/32)##(1/32,0;0,1/64)',
     '1/sqrt((1-1/16-1/32)^2-4/512)##0##0##1/sqrt((1-1/32-1/64)^2-4/2048)', 80),
    ('appell_F2_jordan', 'appell_family', '2##1,1,1,1,1##(1/16,1/64;0,1/16)##(1/32,1/128;0,1/32)',
     '32/29##(1/64+1/128)*(32/29)^2##0##32/29', 80),
    ('appell_F2_noncommuting', 'appell_family', '2##1,1,1,1,1##(0,1/16;0,0)##(0,0;1/32,0)', 'NULL', 80),
    ('appell_F2_nonsquare', 'appell_family', '2##1,1,1,1,1##(0,0)##(0,0)', 'NULL', 80),
    ('appell_F2_pole', 'appell_family', '2##1,1,1,0,1##(0,1/16;0,0)##(0,1/32;0,0)', 'NULL', 80),
    ('appell_F4_outside', 'appell_family', '4##1,1,1,1##(1,1/16;0,1)##(1,1/32;0,1)', 'NULL', 80),
    ('appell_F2_polynomial', 'appell_family', '2##-1,1,1,1,1##(2,1/16;0,2)##(3,1/32;0,3)',
     '-4##-3/32##0##-4', 80)
ON CONFLICT(name) DO UPDATE SET input=excluded.input, expected=excluded.expected, precision=excluded.precision;
