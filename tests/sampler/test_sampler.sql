-- Callback order checks global normalised error priority before the hard evaluation cap.
CREATE TABLE IF NOT EXISTS sampler_priority_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 53 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('sampler.priority','tests/sampler/test_sampler.c','test_sampler_priority_order','sampler_priority_cases','priority')
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO sampler_priority_cases(name,operation,input,expected) VALUES
    ('right_first','priority','[1,100,"y",0,7,false]',
     '["0","1/2","1","1/4","3/4","5/8","7/8"]'),
    ('left_first','priority','[100,1,"y",0,7,false]',
     '["0","1/2","1","1/4","3/4","1/8","3/8"]'),
    ('parameter_tie','priority','[1,1,"y",0,7,false]',
     '["0","1/2","1","1/4","3/4","1/8","3/8"]'),
    ('global_not_recursive','priority','[1,1,"y",0,9,false]',
     '["0","1/2","1","1/4","3/4","1/8","3/8","5/8","7/8"]'),
    ('relative_error_first','priority','[1,100,"y",0.001,7,false]',
     '["0","1/2","1","1/4","3/4","1/8","3/8"]'),
    ('parametric_x_first','priority','[1,100,"x",0,7,false]',
     '["0","1/2","1","1/4","3/4","5/8","7/8"]'),
    ('derivative_priority','priority','[1,100,"y",0,7,true]',
     '["0","1/2","1","1/4","3/4","5/8","7/8"]')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
