-- Independent priority/id removal orders, including caller-defined tie-breaking.
CREATE TABLE IF NOT EXISTS priority_queue_cases (
    name TEXT PRIMARY KEY,
    operation TEXT NOT NULL,
    input TEXT NOT NULL,
    expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 53 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('priority_queue.ordering','tests/priority_queue/test_priority_queue.c','tests.test_priority_queue_ordering',
     'priority_queue_cases','ordering')
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO priority_queue_cases(name,operation,input,expected) VALUES
    ('empty_max','ordering','["max",[]]','[]'),
    ('empty_min','ordering','["min",[]]','[]'),
    ('singleton','ordering','["max",[[7,23]]]','[23]'),
    ('max_unsorted','ordering','["max",[[4,0],[9,1],[1,2],[9,3]]]','[1,3,0,2]'),
    ('min_unsorted','ordering','["min",[[4,0],[9,1],[1,2],[9,3]]]','[2,0,1,3]'),
    ('max_ascending','ordering','["max",[[1,0],[2,1],[3,2],[4,3],[5,4]]]','[4,3,2,1,0]'),
    ('max_descending','ordering','["max",[[5,0],[4,1],[3,2],[2,3],[1,4]]]','[0,1,2,3,4]'),
    ('min_ascending','ordering','["min",[[1,0],[2,1],[3,2],[4,3],[5,4]]]','[0,1,2,3,4]'),
    ('min_descending','ordering','["min",[[5,0],[4,1],[3,2],[2,3],[1,4]]]','[4,3,2,1,0]'),
    ('max_negative','ordering','["max",[[-5,0],[-2,1],[-7,2],[-2,3]]]','[1,3,0,2]'),
    ('min_negative','ordering','["min",[[-5,0],[-2,1],[-7,2],[-2,3]]]','[2,0,1,3]'),
    ('all_equal_priorities','ordering','["max",[[4,9],[4,2],[4,7],[4,0]]]','[0,2,7,9]'),
    ('equal_min_priorities','ordering','["min",[[4,9],[4,2],[4,7],[4,0]]]','[0,2,7,9]'),
    ('duplicate_values','ordering','["max",[[1,3],[1,3],[2,4],[1,3]]]','[4,3,3,3]'),
    ('zero_and_signs','ordering','["max",[[0,0],[-1,1],[1,2],[0,3]]]','[2,0,3,1]'),
    ('extreme_integers','ordering','["max",[[-2147483648,0],[2147483647,1],[0,2]]]','[1,2,0]'),
    ('two_values','ordering','["max",[[1,0],[2,1]]]','[1,0]'),
    ('two_equal_values','ordering','["max",[[1,9],[1,3]]]','[3,9]')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
