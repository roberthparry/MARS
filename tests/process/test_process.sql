-- Literal programme arguments and independent captured-text expectations; lifecycle assertions remain in C.
CREATE TABLE IF NOT EXISTS process_argument_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 53 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('process.arguments','tests/process/test_process.c','tests.test_process_arguments','process_argument_cases','literal')
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO process_argument_cases(name,operation,input,expected) VALUES
    ('ordinary','literal','Hello from MARS','Hello from MARS'),
    ('empty','literal','',''),
    ('spaces','literal','one two  three','one two  three'),
    ('shell_metacharacters','literal','$HOME; $(false) `false` * ?','$HOME; $(false) `false` * ?'),
    ('quotes','literal','a "quoted" value and ''single quotes''','a "quoted" value and ''single quotes'''),
    ('unicode','literal','π — café 🙂','π — café 🙂')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
