-- Physical unit presentations and independent native transcripts; currencies deliberately remain scalar values.
CREATE TABLE IF NOT EXISTS quantity_format_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 80 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('quantity.format','tests/quantity/test_quantity_format.c','tests.run_quantity_format_tests.records',
     'quantity_format_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
WITH units(name) AS (VALUES
    ('1'),('m'),('cm'),('mm'),('km'),('in'),('ft'),('yd'),('mi'),('fur'),('lea'),('au'),('ly'),('pc'),
    ('kg'),('g'),('t'),('uk_ton'),('us_ton'),('lb'),('st'),('oz'),('oz_t'),('s'),('min'),('h'),('d'),
    ('ms'),('us'),('ns'),('ps'),('A'),('K'),('degC'),('degF'),('delta_degC'),('delta_degF'),('mol'),('cd'),
    ('rad'),('deg'),('arcmin'),('arcsec'),('grad'),('mil'),('L'),('mL'),('uk_gal'),('us_gal'),('uk_pt'),('us_pt'),
    ('uk_fl_oz'),('us_fl_oz'),('N'),('J'),('eV'),('GeV'),('lbf'),('ft_lbf'),('Hz'),('W'),('Pa'),('percent'))
INSERT INTO quantity_format_cases(name,operation,input,expected)
SELECT 'canonical_' || name,'{q:0.00' || name || '}','2 [' || name || ']',
       CASE WHEN name LIKE 'delta_%' THEN 'difference(' ELSE '' END || '2.00' ||
       CASE name WHEN '1' THEN '' ELSE name END || CASE WHEN name LIKE 'delta_%' THEN ')' ELSE '' END
FROM units WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
WITH aliases(name,value) AS (VALUES
    ('grad','100'),('grads','100'),('gradian','100'),('gradians','100'),('gon','100'),('gons','100'),
    ('mil','1600'),('mils','1600'),('angular mil','1600'),('angular mils','1600'),
    ('NATO mil','1600'),('NATO mils','1600'),('nato_mil','1600'))
INSERT INTO quantity_format_cases(name,operation,input,expected)
SELECT 'angle_alias_' || name,'{q:0.00' || name || '}','90 [deg]',value || '.00' || name FROM aliases WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO quantity_format_cases(name,operation,input,expected) VALUES
    ('speed_grouping','{q:#,##0.00km/h}','1234 [m/s]','4,442.40km/h'),
    ('speed_space','{q:#,##0.00 km/h}','1234 [m/s]','4,442.40 km/h'),
    ('speed_colour','{q:[Red]0.00km/h}','10 [m/s]',char(27)||'[31m36.00km/h'||char(27)||'[0m'),
    ('negative_zero','{q:0.00m}','-0.0 [m]','-0.00m'),
    ('speed_unit_only','{q:km/h}','10 [m/s]','36 km/h'),
    ('speed_default','{q}','10 [m/s]','10 m/s'),
    ('speed_general','{q:Generalkm/h}','10 [m/s]','36km/h'),
    ('speed_general_retained','{q:General}','10 [m/s]','10 m/s'),
    ('mask_spacing_literal','{q:0.00_mkm/h}','10 [m/s]','36.00 km/h'),
    ('speed_parseable','{q:function}','10 [m/s]','10 [m/s]'),
    ('speed_width','|{q:>16:0.00km/h}|','10 [m/s]','|       36.00km/h|'),
    ('bad_fill','{q:'||char(1)||'>16:0.00km/h}','10 [m/s]','<error>'),
    ('temperature_point','{q:0.0°F}','0 [degC]','32.0°F'),
    ('temperature_difference','{q:0.0degC}','difference(18 [degF])','difference(10.0degC)'),
    ('volume','{q:0.000L}','1 [uk_pt]','0.568L'),
    ('mass','{q:0.0000kg}','1 [lb]','0.4536kg'),
    ('time','{q:0.0h}','5400 [s]','1.5h'),
    ('astronomical','{q:0.00au}','149597870700 [m]','1.00au'),
    ('particle_energy','{q:0.00GeV}','1000000000 [eV]','1.00GeV'),
    ('fraction_mask','{q:?/?in}','0.0127 [m]','1/2in'),
    ('scientific_mask','{q:0.00E+00m}','1234 [m]','1.23E+03m'),
    ('counted_mask','{q:0.0(4)m}','1.25 [m]','1.2500m'),
    ('dimensionless_percent','{q:0.0%}','1/2 [1]','50.0%'),
    ('percent_unit_input','{q:0.0%}','50 [percent]','50.0%'),
    ('dms_degrees','{q:dms}','12.5 [deg]','12°30′00″'),
    ('dms_colour','{q:[Red]dms}','90 [deg]',char(27)||'[31m90°00′00″'||char(27)||'[0m'),
    ('dms_grads','{q:dms}','100 [grad]','90°00′00″'),
    ('dms_mils','{q:dms}','1600 [mil]','90°00′00″'),
    ('dms_arcminutes','{q:dms}','750 [arcmin]','12°30′00″'),
    ('dms_arcseconds','{q:.3dms}','45000 [arcsec]','12°30′00″'),
    ('dms_negative','{q:dms}','-1/2 [deg]','-0°30′00″'),
    ('dms_whitespace','{q: dms}','90 [deg]','90°00′00″'),
    ('dms_carry','{q:.0dms}','7199999/2000 [arcsec]','1°00′00″'),
    ('complex_scalar','{q}','3+4i [m]','(3 + 4i) m'),
    ('complex_mask_reject','{q:0.0m}','3+4i [m]','<error>'),
    ('bad_dimensions','{q:0.00s}','1 [m]','<error>'),
    ('bad_dms_dimensions','{q:dms}','1 [m]','<error>'),
    ('bad_dms_complex','{q:dms}','1+i [rad]','<error>'),
    ('unknown_unit','{q:0.00furlong_per_week}','1 [m]','<error>'),
    ('currency_not_a_unit','{q:0.00GBP}','1 [1]','<error>')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
