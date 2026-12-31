-- Pre-migration numerical fingerprints: preserve refinement order as well as the returned approximation.
CREATE TABLE IF NOT EXISTS integrator_priority_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 53 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('integrator.priority','tests/integrator/test_integrator.c','tests.test_priority_refinement_order',
     'integrator_priority_cases','refinement')
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO integrator_priority_cases(name,operation,input,expected) VALUES
    ('cusp','refinement','["abs(x-0.37123456789)",64]',
     '[0,17,"0.26658053650652502","3.780562872637498e-13"]'),
    ('oscillatory_eight','refinement','["abs(sin(97*x)+cos(31*x)/3)",8]',
     '[1,8,"0.66518830154683051","0.047239511332201514"]'),
    ('oscillatory_sixty_four','refinement','["abs(sin(97*x)+cos(31*x)/3)",64]',
     '[1,64,"0.66559002863266203","0.00035880751859059272"]'),
    ('oscillatory_growth','refinement','["abs(sin(97*x)+cos(31*x)/3)",512]',
     '[0,444,"0.66495293951611545","9.9882304943268791e-13"]')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
