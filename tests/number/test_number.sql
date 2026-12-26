-- Precision regressions for previously failing or timed-out benchmark functions.

CREATE TABLE IF NOT EXISTS number_indexed_zeta_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 50 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.indexed_zeta','tests/number/test_number_inverse.c','tests.run_number_inverse_tests',
     'number_indexed_zeta_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO number_indexed_zeta_cases(name,operation,input,expected,precision) VALUES
    ('first_zero','1:0','0','0.5+14.134725141734694i',50),
    ('second_zero','2:0','0','0.5+21.022039638771555i',105),
    ('third_zero','3:0','0','0.5+25.010857580145689i',50),
    -- Independent ordinal checks: https://www.fungrim.org/topic/Zeros_of_the_Riemann_zeta_function.html
    ('fifteenth_zero','15:0:224','0','0.5+65.1125440480816066608750542531837050293481492951667224059665i',58),
    ('fiftieth_zero','50:0:256','0','0.5+143.11184580762063273940512386891392996623310243035i',78),
    ('lower_fifteenth','-15:0:224','0','0.5-65.1125440480816066608750542531837050293481492951667224059665i',58),
    ('lower_first','-1:0','0','0.5-14.134725141734694i',50),
    ('lower_second','-2:0','0','0.5-21.022039638771555i',50),
    ('lower_third','-3:0','0','0.5-25.010857580145689i',50),
    ('fallback_zero','1:3','0','0.5+14.134725141734694i',105),
    ('unit_target','1:0','1','1.407788040652887+23.327987754559104i',50),
    ('complex_near_real_upper','1:0','2-0.25i','germ',50),
    ('complex_near_real_lower','-1:0','2+0.25i','germ',50),
    ('qcomplex_first','1:1','0','0.5+14.134725141734694i',50),
    ('qcomplex_zero_index','0:1','0','NAN',50),
    ('qfloat_nonreal','1:2','0','NAN',34),
    ('zero_index','0:0','0','NAN',50),
    ('index_limit','513:0','0','NAN',50),
    ('nonfinite_target','1:0','INF','NAN',50)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;
INSERT INTO number_indexed_zeta_cases(name,operation,input,expected,precision) VALUES
    ('maximum_precision','1:0:6656','0','0.5+14.134725141734694i',2000),
    ('near_one_exclusion','1:0',
     '100000000000000000000000000000000000000000000000001/100000000000000000000000000000000000000000000000000','NAN',50),
    ('left_boundary_root','1:0','-0.5','NAN',50)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Complex Lambert branches must retain MPFR/MPC precision rather than falling back to double-double.
CREATE TABLE IF NOT EXISTS number_lambert_w_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 105 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.lambert_w_precision','tests/number/test_number_backend_parity.c',
     'tests.run_number_backend_parity_tests.test_number_lambert_precision','number_lambert_w_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO number_lambert_w_cases(name,operation,input,expected,precision)
WITH precisions(digits) AS (VALUES (34),(105),(300),(1000)),
fixtures(name,operation,input,expected) AS (VALUES
    ('positive_lower','-1:0','5.0','5'),
    ('negative_principal','0:0','-2','-2'),
    ('small_lower','-1:0','1e-1000','1e-1000'),
    ('large_second','2:0','1e1000','1e1000'),
    ('principal_complex','0:1','0.25+0.5i','0.25+0.5i'),
    ('principal_origin','0:1','0','0'),
    ('principal_branchpoint','0:1','-0.999+0.001i','-0.999+0.001i'),
    ('lower_branchpoint','-1:1','-1.001-0.001i','-1.001-0.001i'),
    ('lower_real','-1:1','-2','-2'),
    ('lower_complex','-1:1','1-6i','1-6i'),
    ('upper_complex','1:1','1+6i','1+6i'),
    ('second_complex','2:1','1+12i','1+12i'),
    ('negative_second_complex','-2:1','1-12i','1-12i'))
SELECT name||'_'||digits,operation||':0',input,expected,digits FROM fixtures CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;
INSERT INTO number_lambert_w_cases(name,operation,input,expected,precision) VALUES
    ('positive_lower_maximum_bits','-1:0:262144','5.0','5',64)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Selected monotone branches and their analytic continuations; assertions remain native C.
CREATE TABLE IF NOT EXISTS number_inverse_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 50 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.inverse','tests/number/test_number_inverse.c','tests.run_number_inverse_tests','number_inverse_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;

-- Both positive gamma branches share the gamma family and preserve relative accuracy near zero.
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label) AS (VALUES (18,'gammainv_m1'),(19,'lgammainv_m1')),
arguments(label,x) AS (VALUES ('tiny','1e-47'),('half','0.5'),('upper','1.4'),('near_minimum','1.46')),
precisions(digits) AS (VALUES (34),(105),(300)),
backends(backend) AS (VALUES (0),(1),(2),(3),(4))
SELECT f.label||'_'||a.label||'_'||digits||'_'||backend,i||':'||backend||':0',x,x,digits
FROM functions f CROSS JOIN arguments a CROSS JOIN precisions CROSS JOIN backends
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label) AS (VALUES (18,'gammainv_m1'),(19,'lgammainv_m1')),
precisions(digits) AS (VALUES (34),(105),(300)),backends(backend) AS (VALUES (0),(3),(4))
SELECT label||'_complex_'||digits||'_'||backend,i||':'||backend||':0','0.5+0.125i','0.5+0.125i',digits
FROM functions CROSS JOIN precisions CROSS JOIN backends
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH fixtures(name,i,input,expected) AS (VALUES
    ('gamma_principal_unity',20,'1','2'),
    ('gamma_lower_unity',18,'1','1'),
    ('loggamma_lower_zero',19,'0','1'),
    ('gamma_lower_invalid',18,'0.25','NAN'),
    ('gamma_lower_zero',18,'0','NAN'),
    ('gamma_lower_negative',18,'-1','NAN'),
    ('loggamma_lower_invalid',19,'-0.25','NAN')),
backends(backend) AS (VALUES (0),(1),(2),(3),(4))
SELECT name||'_'||backend,i||':'||backend||':1',input,expected,105
FROM fixtures CROSS JOIN backends
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;
INSERT INTO number_inverse_cases(name,operation,input,expected,precision) VALUES
    ('gamma_lower_tiny_1000','18:0:0','1e-1000','1e-1000',1000),
    ('loggamma_lower_tiny_1000','19:0:0','1e-1000','1e-1000',1000),
    ('gamma_principal_below_unity','20:0:0','1.75','1.75',105)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Residual and derivative-sign checks remain meaningful arbitrarily close to the positive gamma minimum.
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH precisions(digits) AS (VALUES (150),(300),(1000))
SELECT 'gamma_lower_stationary_'||digits,'18:0:3',
       '0.885603194410888700278815900582588733207951533669903448871200166',
       '0.885603194410888700278815900582588733207951533669903448871200166',digits
FROM precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH backends(backend) AS (VALUES (0),(3),(4)),precisions(digits) AS (VALUES (34),(105))
SELECT 'gamma_principal_complex_below_unity_'||digits||'_'||backend,
       '20:'||backend||':0','1.75+0.01i','1.75+0.01i',digits
FROM backends CROSS JOIN precisions
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label) AS (VALUES (11,'pdf'),(12,'logpdf')),
backends(backend) AS (VALUES (0),(1),(2),(3),(4))
SELECT label||'_rounded_peak_'||backend,i||':'||backend||':2','0','0',80
FROM functions CROSS JOIN backends
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label,x) AS (VALUES
    (0,'zetainv','2.5'),
    (1,'digammainv','2.5'),
    (2,'trigammainv','2.5'),
    (3,'tetragammainv','2.5'),
    (4,'E1inv','2.5'),
    (5,'Eiinv','2.5'),
    (6,'Liinv','2.5'),
    (7,'diloginv','-2.5'),
    (8,'polylog1inv','0.5'),
    (9,'lgammainv','2.5'),
    (10,'factorialinv','2.5'),
    (11,'normal_pdfinv','2.5'),
    (12,'normal_logpdfinv','2.5'),
    (13,'sincinv','0.5'),
    (14,'clausen2inv','0.5'),
    (15,'zetapinv','2.5')),
precisions(digits) AS (VALUES (34),(80),(150)),
backends(backend) AS (VALUES (0),(1),(2),(3),(4))
SELECT label||'_real_'||digits||'_'||backend,i||':'||backend||':0',x,x,digits
FROM functions CROSS JOIN precisions CROSS JOIN backends
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,precision=excluded.precision;

INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label,x) AS (VALUES
    (0,'zetainv','2.5'),
    (1,'digammainv','2.5'),
    (2,'trigammainv','2.5'),
    (3,'tetragammainv','2.5'),
    (4,'E1inv','2.5'),
    (5,'Eiinv','2.5'),
    (6,'Liinv','2.5'),
    (7,'diloginv','-2.5'),
    (8,'polylog1inv','0.5'),
    (9,'lgammainv','2.5'),
    (10,'factorialinv','2.5'),
    (11,'normal_pdfinv','2.5'),
    (12,'normal_logpdfinv','2.5'),
    (13,'sincinv','0.5'),
    (14,'clausen2inv','0.5'),
    (15,'zetapinv','2.5')),
precisions(digits) AS (VALUES (34),(80)),backends(backend) AS (VALUES (0),(3),(4))
SELECT label||'_complex_'||digits||'_'||backend,i||':'||backend||':0',x||'+0.125i',x||'+0.125i',digits
FROM functions CROSS JOIN precisions CROSS JOIN backends
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,precision=excluded.precision;

INSERT INTO number_inverse_cases(name,operation,input,expected,precision) VALUES
    ('hurwitz_s_real','16:0:0','2.5;1.5','2.5',80),
    ('hurwitz_a_real','17:0:0','1.5;2.5','1.5',80),
    ('hurwitz_s_complex','16:0:0','2.5+0.125i;1.5','2.5+0.125i',80),
    ('hurwitz_a_complex','17:0:0','1.5+0.125i;2.5','1.5+0.125i',80),
    ('hurwitz_s_qfloat','16:2:0','2.5;1.5','2.5',34),
    ('hurwitz_a_qfloat','17:2:0','1.5;2.5','1.5',34),
    ('hurwitz_s_qcomplex','16:3:0','2.5+0.125i;1.5','2.5+0.125i',34),
    ('hurwitz_a_qcomplex','17:3:0','1.5+0.125i;2.5','1.5+0.125i',34),
    ('zeta_one_invalid','0:0:3','1','1',80),
    ('zeta_negative_invalid','0:0:3','-2','-2',80),
    ('zeta_nan','0:0:1','NAN','NAN',80),
    ('trigamma_zero_invalid','2:0:1','0','NAN',80),
    ('trigamma_negative_invalid','2:0:1','-1','NAN',80),
    ('tetragamma_positive_invalid','3:0:1','1','NAN',80),
    ('e1_negative_invalid','4:0:1','-1','NAN',80),
    ('dilog_outside_branch','7:0:1','2','NAN',80),
    ('lgamma_below_minimum','9:0:1','-1','NAN',80),
    ('factorial_below_minimum','10:0:1','0.5','NAN',80),
    ('pdf_above_peak','11:0:1','0.5','NAN',80),
    ('pdf_zero_invalid','11:0:1','0','NAN',80),
    ('pdf_peak_endpoint','11:0:0','0','0',80),
    ('logpdf_peak_endpoint','12:0:0','0','0',80),
    ('dilog_one_endpoint','7:0:0','1','1',80),
    ('tetragamma_qfloat_reflection','3:2:2','0.25','0.25',34),
    ('tetragamma_qcomplex_reflection','3:3:2','0.25+0.125i','0.25+0.125i',34),
    ('tetragamma_qcomplex_forward','3:3:2','2.5+0.125i','2.5+0.125i',34),
    ('tetragamma_qcomplex_conjugate','3:3:2','2.5-0.125i','2.5-0.125i',34),
    ('logpdf_above_peak','12:0:1','0','NAN',80),
    ('sinc_negative_invalid','13:0:1','-0.1','NAN',80),
    ('sinc_above_peak','13:0:1','1.1','NAN',80),
    ('sinc_zero','13:0:1','0','1',80),
    ('sinc_one','13:0:1','1','0',80),
    ('clausen_zero','14:0:1','0','0',80),
    ('clausen_above_peak','14:0:1','2','NAN',80),
    ('zetap_positive_invalid','15:0:1','1','NAN',80),
    ('hurwitz_s_bad_shift','16:0:1','2;0.5','NAN',80),
    ('hurwitz_a_bad_exponent','17:0:1','2;1','NAN',80),
    ('hurwitz_s_bad_target','16:0:1','0;2','NAN',80),
    ('hurwitz_a_bad_target','17:0:1','0;2','NAN',80),
    ('factorial_120','10:0:1','120','5',80),
    ('lgamma_zero','9:0:1','0','2',80),
    ('polylog1_zero','8:0:1','0','0',80),
    ('polylog1_tiny','8:0:1','1e-400','1e-400',80),
    ('polylog1_tiny_complex','8:0:1','1e-400+2e-400i','1e-400+2e-400i',80),
    ('digamma_small','1:0:0','1e-100','1e-100',80),
    ('trigamma_large','2:0:0','1e100','1e100',80),
    ('tetragamma_large','3:0:0','1e100','1e100',80),
    ('ei_small','5:0:0','1e-100','1e-100',80),
    ('e1_small','4:0:0','1e-100','1e-100',80)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,precision=excluded.precision;
-- Independent 2048-bit MPFR constants from closed identities, eint, and a centred zeta difference
-- with step 2^-800. These targets do not call any MARS forward or inverse special-function implementation.
INSERT INTO number_inverse_cases(name,operation,input,expected,precision) VALUES
    ('zeta_two_independent','0:0:1','1.64493406684822643647241516664602518921894990120679843773555822937000747040320087383362890061975870530400431896233719067962872468700500778793510294633086627683173330936776260509525100687214005479681155879489036082327776191984075645587696323563670971','2',150),
    ('trigamma_one_independent','2:0:1','1.64493406684822643647241516664602518921894990120679843773555822937000747040320087383362890061975870530400431896233719067962872468700500778793510294633086627683173330936776260509525100687214005479681155879489036082327776191984075645587696323563670971','1',150),
    ('digamma_one_independent','1:0:1','-0.577215664901532860606512090082402431042159335939923598805767234884867726777664670936947063291746749514631447249807082480960504014486542836224173997644923536253500333742937337737673942792595258247094916008735203948165670853233151776611528621199501508','1',150),
    ('sinc_half_independent','13:0:1','0.636619772367581343075535053490057448137838582961825794990669376235587190536906140360455211065012343824291370907031832147571647384458314611511869642926799356916959867749636310292310985587701230754869571584869590646773449560966894516047329520456890799','0.5',150),
    ('dilog_half_independent','7:0:1','0.5822405264650125059026563201596801087441984748061264254343470478731710440716832008168403185879158571856443606504891465991867981368233696423787738257250109929962743222844331003799992915992481983519651639544303608552353044440070694089579882524048425895','0.5',150),
    ('polylog1_half_independent','8:0:1','0.6931471805599453094172321214581765680755001343602552541206800094933936219696947156058633269964186875420014810205706857336855202357581305570326707516350759619307275708283714351903070386238916734711233501153644979552391204751726815749320651555247341395','0.5',150),
    ('density_two_independent','11:0:1','0.05399096651318805195056420041071358173981454044685830746811774339465122742609319420749797088683425747806816278644593579336513051790502891326356876171873958786704437441710511497827956877044247747916349591447865877708829868289527999907374991197081258282','2',150),
    ('logdensity_two_independent','12:0:1','-2.918938533204672741780329736405617639861397473637783412817151540482765695927260397694743298635954197622005646624634337446366862881840793572155875915222681393603560742547358669046395905991380805630163234873094627374625518251694954477410095859351391982','2',150),
    ('e1_one_independent','4:0:1','0.2193839343955202736771637754601216490310472934069082075779786130735686985591415447222102510351372499547582346308741095901763785205370960099567044878767774129313472607957338658928051397881295371811343600593450128247655854623683249694880733436798274707','1',150),
    ('ei_one_independent','5:0:1','1.895117816355936755466520934331634269017060581732707591646228431882513834533804153548900710126138956971811095317944653742588149164163064688088186682538828669632338545095227555258481392212166459936359948543306285455761625228166868118802856637846665687','1',150),
    ('li_two_independent','6:0:1','1.045163780117492784844588889194613136522615578151201575832909144075013205210359530172717405626383356306020829768874746622285239785219650279021082334557845405515905300322263274828454390514853496622863305476199330304419170943406418354714966728596717017','2',150),
    ('zetap_two_independent','15:0:1','-0.9375482543158437537025740945678649778978602886148299258854334803604438113127075227936894151411515174931138211624163853505940417159617332471971851749124026882144437001639310150451071603735748731352956057133552593318050514872534799984717397570317550303','2',150)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,precision=excluded.precision;

-- Non-real Gaussian targets exercise both sides of the logarithm cut and the density peak.
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label) AS (VALUES (11,'pdf'),(12,'logpdf')),
targets(label,value) AS (VALUES
    ('upper','0.125+0.125i'),
    ('lower','0.125-0.125i'),
    ('negative_upper','-0.125+0.125i'),
    ('negative_lower','-0.125-0.125i'),
    ('above_peak_upper','0.5+0.125i'),
    ('above_peak_lower','0.5-0.125i'),
    ('tiny','1e-100+1e-100i'),
    ('large','1e100-1e100i')),
precisions(digits) AS (VALUES (34),(80),(300)),
backends(backend) AS (VALUES (0),(3),(4))
SELECT 'gaussian_'||functions.label||'_'||targets.label||'_'||digits||'_'||backend,
       i||':'||backend||':3',value,value,digits
FROM functions CROSS JOIN targets CROSS JOIN precisions CROSS JOIN backends
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

INSERT INTO number_inverse_cases(name,operation,input,expected,precision) VALUES
    ('zeta_paired_high_real','0:0:0','2.5','2.5',300),
    ('zeta_paired_high_upper','0:0:0','2.5+0.125i','2.5+0.125i',300),
    ('zeta_paired_high_lower','0:0:0','2.5-0.125i','2.5-0.125i',300),
    ('zeta_paired_near_one','0:0:3','1.000000000000000000000000000001',
        '1.000000000000000000000000000001',300),
    ('zeta_paired_near_one_complex','0:0:3','1.000000000000000000000000000001+1e-30i',
        '1.000000000000000000000000000001+1e-30i',300),
    ('tetragamma_high_real','3:0:0','2.5','2.5',300),
    ('tetragamma_high_complex','3:0:0','2.5+0.125i','2.5+0.125i',300),
    ('hurwitz_a_high_integral','17:0:0','1.5+0.125i;2','1.5+0.125i',300),
    ('hurwitz_a_high_fractional','17:0:0','1.5+0.125i;2.5','1.5+0.125i',300)
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Paired evaluations retain the selected branches around the gamma minimum and sinc endpoints.
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label,x) AS (VALUES
    (9,'lgamma_near_minimum','1.5'),(9,'lgamma_negative_target','1.75'),(9,'lgamma_zero','2'),
    (9,'lgamma_positive','3'),(9,'lgamma_large','10'),
    (10,'factorial_near_minimum','0.5'),(10,'factorial_below_one','0.75'),(10,'factorial_one','1'),
    (10,'factorial_positive','2'),(10,'factorial_large','9'),
    (13,'sinc_lower','0.125'),(13,'sinc_centre','0.5'),(13,'sinc_upper','0.875')),
precisions(digits) AS (VALUES (34),(150),(300)),
offsets(label,suffix) AS (VALUES ('real',''),('complex','+0.125i'))
SELECT 'paired_'||functions.label||'_'||offsets.label||'_'||digits,
       i||':0:0',x||suffix,x||suffix,digits
FROM functions CROSS JOIN precisions CROSS JOIN offsets WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH exponents(label,x) AS (VALUES ('near_pole','1.125'),('ordinary','2.5')),
shifts(label,a) AS (VALUES ('one','1'),('fractional','1.5'),('large','8')),
precisions(digits) AS (VALUES (34),(150),(300)),
offsets(label,suffix) AS (VALUES ('real',''),('complex','+0.125i'))
SELECT 'paired_hurwitz_s_'||exponents.label||'_'||shifts.label||'_'||offsets.label||'_'||digits,
       '16:0:0',x||suffix||';'||a,x||suffix,digits
FROM exponents CROSS JOIN shifts CROSS JOIN precisions CROSS JOIN offsets WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Larger conjugate offsets exercise continuation predictors and the nearby sinc stationary point.
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label,x,parameter) AS (VALUES
    (0,'zeta','2.5',NULL),(1,'digamma','0.25',NULL),(2,'trigamma','1.5',NULL),
    (3,'tetragamma','2',NULL),(9,'lgamma','2.5',NULL),(10,'factorial','1.5',NULL),
    (14,'clausen','0.5',NULL),(16,'hurwitz_s','2.5','1.5'),(17,'hurwitz_a','1.5','2.5')),
precisions(digits) AS (VALUES (34),(150),(300)),
offsets(label,suffix) AS (VALUES ('upper','+0.5i'),('lower','-0.5i'))
SELECT 'continuation_'||functions.label||'_'||offsets.label||'_'||digits,
       i||':0:0',x||suffix||coalesce(';'||parameter,''),x||suffix,digits
FROM functions CROSS JOIN precisions CROSS JOIN offsets WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH precisions(digits) AS (VALUES (34),(150),(300)),
offsets(label,suffix) AS (VALUES ('upper','+0.015625i'),('lower','-0.015625i'))
SELECT 'continuation_sinc_near_peak_'||label||'_'||digits,
       '13:0:0','0.015625'||suffix,'0.015625'||suffix,digits
FROM precisions CROSS JOIN offsets WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Benchmark operands are checked by forward composition outside every timed interval.
INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH precisions(digits) AS (VALUES (150),(300),(1250)),
offsets(label,suffix) AS (VALUES ('upper','+0.125i'),('lower','-0.125i'))
SELECT 'zetapinv_guard_budget_'||label||'_'||digits,'15:0:3',
       '-1'||suffix,'-1'||suffix,digits
FROM precisions CROSS JOIN offsets WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

INSERT INTO number_inverse_cases(name,operation,input,expected,precision)
WITH functions(i,label,target,parameter) AS (VALUES
    (0,'zetainv','2',NULL),
    (1,'digammainv','1',NULL),
    (2,'trigammainv','1',NULL),
    (3,'tetragammainv','-1',NULL),
    (4,'invE1','0.25',NULL),
    (5,'invEi','1',NULL),
    (6,'invLi','1',NULL),
    (7,'diloginv','0.5',NULL),
    (8,'polylog1inv','0.5',NULL),
    (9,'lgammainv','1',NULL),
    (10,'factorialinv','2',NULL),
    (11,'normal_pdfinv','0.125',NULL),
    (12,'normal_logpdfinv','-2',NULL),
    (13,'invsinc','0.5',NULL),
    (14,'clausen2inv','0.5',NULL),
    (15,'zetapinv','-1',NULL),
    (16,'invzetah_s','1','1.5'),
    (17,'invzetah_a','1','2')),
backends(backend,complex_input) AS (VALUES (0,0),(1,0),(2,0),(3,0),(4,0),(0,1),(3,1),(4,1)),
inputs AS (
    SELECT *, target || CASE WHEN complex_input THEN '+0.125i' ELSE '' END AS value
    FROM functions CROSS JOIN backends
)
SELECT 'benchmark_'||label||'_'||backend||'_'||complex_input,i||':'||backend||':3',
       value || CASE WHEN parameter IS NULL THEN '' ELSE ';'||parameter END,value,80
FROM inputs WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

CREATE TABLE IF NOT EXISTS number_dms_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 80 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.dms','tests/number/test_number_dms.c','tests.run_number_dms_tests','number_dms_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO number_dms_cases(name,operation,input,expected) VALUES
    ('radians_pi_half','{angle:.3dms}','pi/2','90°00′00″'),
    ('radians_default','{angle:dms}','pi/2','90°00′00″'),
    ('radians_zero','{angle:dms}','0','0°00′00″'),
    ('radians_one','{angle:.3dms}','1','57°17′44.806″'),
    ('radians_negative','{angle:.3dms}','-1','-57°17′44.806″'),
    ('radians_whole_seconds','{angle:.0dms}','1','57°17′45″'),
    ('radians_colour','{angle:[Red].3dms}','pi/2',char(27)||'[31m90°00′00″'||char(27)||'[0m'),
    ('negative_zero','{angle:.3dms}','-0','-0°00′00″'),
    ('degrees_half','degrees:3','12.5','12°30′00″'),
    ('degrees_negative','degrees:3','-0.5','-0°30′00″'),
    ('degrees_seconds','degrees:3','1/3600','0°00′01″'),
    ('degrees_fractional_seconds','degrees:3','1/7200','0°00′00.5″'),
    ('degrees_minute_carry','degrees:0','1199999/72000000','0°01′00″'),
    ('degrees_hour_carry','degrees:0','7199999/7200000','1°00′00″'),
    ('degrees_no_wrap','degrees:0','720','720°00′00″'),
    ('degrees_large_exact','degrees:0',
     '123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890',
     '123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890°00′00″'),
    ('radians_nan','{angle:dms}','nan','<error>'),
    ('radians_infinity','{angle:dms}','inf','<error>'),
    ('complex_rejected','{angle:dms}','1+i','<error>'),
    ('alternate_rejected','{angle:#dms}','1','<error>'),
    ('unnecessary_suffix_rejected','{angle:dms_rad}','1','<error>')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;

CREATE TABLE IF NOT EXISTS number_exact_rounding_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 17 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.exact_rounding','tests/number/test_number_exact.c','tests.run_number_exact_backend_tests.rounding',
     'number_exact_rounding_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
WITH digits AS (
    SELECT replace(printf('%100s',''),' ','0') AS zeros, replace(printf('%100s',''),' ','9') AS nines
), arguments(name,input,down,up,nearest) AS (
    SELECT 'large_integer','1'||zeros,'1'||zeros,'1'||zeros,'1'||zeros FROM digits
    UNION ALL SELECT 'below_integer',nines||nines||'/1'||zeros,nines,'1'||zeros,'1'||zeros FROM digits
    UNION ALL SELECT 'negative_above_integer','-'||nines||nines||'/1'||zeros,
                     '-1'||zeros,'-'||nines,'-1'||zeros FROM digits
    UNION ALL SELECT 'small_positive','1/1'||zeros,'0','1','0' FROM digits
    UNION ALL SELECT 'small_negative','-1/1'||zeros,'-1','0','0' FROM digits
), operations(operation) AS (VALUES('floor'),('ceil'),('round')),
precisions(precision) AS (VALUES(17),(80),(300))
INSERT INTO number_exact_rounding_cases(name,operation,input,expected,precision)
SELECT name||'_'||operation||'_'||precision,operation,input,
       CASE operation WHEN 'floor' THEN down WHEN 'ceil' THEN up ELSE nearest END,precision
FROM arguments CROSS JOIN operations CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
                               expected=excluded.expected,precision=excluded.precision;

CREATE TABLE IF NOT EXISTS number_exact_beta_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL DEFAULT 'beta', input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 32 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.exact_beta','tests/number/test_number_exact.c','tests.run_number_exact_backend_tests',
     'number_exact_beta_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
WITH precisions(digits) AS (VALUES(32),(80),(300)), arguments(name,input,expected) AS (VALUES
    ('four_two','4;2','1/20'),
    ('seven_eight','7;8','1/24024'),
    ('two_three','2;3','1/12'),
    ('unit','1;1','1'),
    ('reciprocal','1;37','1/37'),
    ('symmetric','10;10','1/923780'),
    ('hundred_two','100;2','1/10100'),
    ('budget_limit','200;200',
     '1/10295250013541443297297588032040198675721092538107764823484905957592333237265195859833659551897649295156404859750677412000'),
    ('sum_overflow','18446744073709551615;2','1/340282366920938463444927863358058659840'),
    ('wide_argument','18446744073709551616;2','1/340282366920938463481821351505477763072'),
    ('wide_reciprocal','1;18446744073709551616','1/18446744073709551616'))
INSERT INTO number_exact_beta_cases(name,operation,input,expected,precision)
SELECT name || '_' || digits,
       CASE WHEN (digits = 32 AND name IN ('sum_overflow','wide_argument')) OR
                 (digits < 300 AND name = 'budget_limit') THEN 'rounded' ELSE 'beta' END,
       input,expected,digits FROM arguments CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Each precision is decimal significant digits; reference calculations and checks remain in C.
CREATE TABLE IF NOT EXISTS number_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 32 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))
) WITHOUT ROWID;
CREATE INDEX IF NOT EXISTS number_cases_operation ON number_cases(operation, name);

-- Independent finite powers and a full-width Euler--Maclaurin tail check integral-order polygamma dispatch.
WITH precisions(digits) AS (VALUES (34),(80),(300)),
orders(label,value) AS (VALUES ('two','2'),('three','3'),('four','4'),('eight','8'),
    ('limit','32'),('beyond','33'),('fractional','1.5')),
offsets(label,value) AS (VALUES ('real','0.5'),('upper','0.75+0.125i'),('lower','0.75-0.125i'),
    ('left','-0.75+0.125i'),('near_pole','0.0001+0.0002i'),('imaginary','0.125+16i'))
INSERT INTO number_cases(name,operation,input,expected,precision)
SELECT 'hurwitz_integer_'||orders.label||'_'||offsets.label||'_'||digits,
       'zetah_integer_reference',orders.value||';'||offsets.value,'0',digits
FROM orders CROSS JOIN offsets CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Preserve both signed banks when a finite sum passes negative real shifted bases.
WITH precisions(digits) AS (VALUES (34),(80),(300)),
operations(label,value,operation) AS (VALUES
    ('fractional','1.5','zetah_integer_reference'),('slope','2','zatahp_reference')),
offsets(label,value) AS (VALUES ('upper','-0.75+0.0i'),('lower','-0.75-0.0i'))
INSERT INTO number_cases(name,operation,input,expected,precision)
SELECT 'hurwitz_shift_cut_'||operations.label||'_'||offsets.label||'_'||digits,
       operations.operation,operations.value||';'||offsets.value,'0',digits
FROM operations CROSS JOIN offsets CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.sgn','tests/number/test_number_special_functions.c',
     'tests.run_number_special_function_tests.test_number_sgn','number_cases','sgn')
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
WITH precisions(digits) AS (VALUES(80),(160),(300)), cases(name,input,expected) AS (VALUES
    ('first_quadrant','3+4i','0.6+0.8i'),
    ('second_quadrant','-3+4i','-0.6+0.8i'),
    ('third_quadrant','-3-4i','-0.6-0.8i'),
    ('fourth_quadrant','3-4i','0.6-0.8i'),
    ('positive_imaginary','2i','i'),
    ('negative_imaginary','-2i','-i'),
    ('tiny_imaginary','1e-10000i','i'),
    ('large','3e10000+4e10000i','0.6+0.8i'),
    ('small','3e-10000+4e-10000i','0.6+0.8i'),
    ('positive_real','7','1'),
    ('negative_real','-7','-1'),
    ('zero','0','0'))
INSERT INTO number_cases(name,operation,input,expected,precision)
SELECT 'sgn_' || name || '_' || digits, 'sgn', input, expected, digits FROM cases CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,precision=excluded.precision;

-- Full-width defining-series references exercise product trees and both precision crossovers.
WITH precisions(digits) AS (VALUES(80),(300),(900),(1234)),
operations(name) AS (VALUES('bessel_i_reference'),('bessel_j_reference'),
    ('struve_h_reference'),('struve_l_reference')),
arguments(name,nu,z) AS (VALUES
    ('real','2','0.7'),
    ('zero_order','0','0.75+0.125i'),
    ('larger_order','5','1.25+0.125i'),
    ('complex_argument','2','0.7+0.125i'),
    ('complex_order','0.5+0.125i','1.25-0.125i'),
    ('negative_bank','0.5','-1.25+0i'),
    ('negative_order','-0.5','0.75+0.125i'),
    ('outside_radius','2','7+0.125i'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'cylinder_tree_' || operations.name || '_' || arguments.name || '_' || digits,
       operations.name, nu || ';' || z, '0', digits
FROM precisions CROSS JOIN operations CROSS JOIN arguments;

WITH precisions(digits) AS (VALUES(80),(300),(900),(1234)), derivative(value) AS (VALUES('0'),('1')),
arguments(name,mu,nu,z) AS (VALUES
    ('real','0.5','0.7','1.2'),
    ('complex','0.5+0.125i','0.7+0.125i','1.2+0.125i'),
    ('conjugate','0.5-0.125i','0.7-0.125i','1.2-0.125i'),
    ('negative_bank','0.5','0.7','-1.2+0i'),
    ('vanishing_leading_derivative','-1','0.7+0.125i','0.75+0.125i'),
    ('negative_lower','-4.125','0.75','0.7+0.125i'),
    ('outside_radius','0.5+0.125i','0.7','7+0.125i'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'cylinder_tree_lommel_' || name || '_' || value || '_' || digits, 'lommel_reference',
       mu || ';' || nu || ';' || z || ';' || value, '0', digits
FROM precisions CROSS JOIN derivative CROSS JOIN arguments;

INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision) VALUES
    ('cylinder_tree_alias_real','two_lower_alias','1.25;2.5;-0.5;1','0',1234),
    ('cylinder_tree_alias_complex','two_lower_alias','1.25+0.125i;2.5-0.125i;0.7+0.125i;0.5+0.125i','0',1234),
    ('cylinder_tree_alias_zero_weight','two_lower_alias','1.25;2.5;-0.5;0','0',1234),
    ('cylinder_tree_reject_lower','two_lower_reject','-0.5;1.5;0.25;1','0',1234),
    ('cylinder_tree_reject_radius','two_lower_reject','1;2;8.125;1','0',1234),
    ('cylinder_tree_reject_weight','two_lower_reject','1;2;0.25;33','0',1234);

WITH families(value) AS (VALUES(2),(3),(4)), precisions(digits) AS (VALUES(80),(300),(1234)),
arguments(name,x,y) AS (VALUES('real','0.0625','0.03125'),
    ('complex','0.0625+0.015625i','0.03125-0.015625i'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'appell_family_reduction_' || value || '_' || name || '_' || digits,
       'appell_family_reduction', value || ';' || x || ';' || y, '0', digits
FROM families CROSS JOIN precisions CROSS JOIN arguments;

WITH families(value) AS (VALUES(2),(3),(4)),
arguments(name,x,y) AS (VALUES('real','0.0625','0.03125'),
    ('complex','0.0625+0.015625i','0.03125-0.015625i'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'appell_family_reduction_native_' || value || '_' || name,
       'appell_family_reduction_native', value || ';' || x || ';' || y, '0', 32
FROM families CROSS JOIN arguments;

WITH families(value) AS (VALUES(2),(3),(4)), precisions(digits) AS (VALUES(80),(300),(1234)),
arguments(name, x, y) AS (VALUES
    ('real','0.0625','0.03125'),
    ('complex','0.0625+0.015625i','0.03125-0.015625i'),
    ('conjugate','0.0625-0.015625i','0.03125+0.015625i'),
    ('negative','-0.125','0.0625'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'appell_family_' || value || '_' || name || '_' || digits, 'appell_family',
       value || ';' || x || ';' || y, '0', digits FROM families CROSS JOIN precisions CROSS JOIN arguments;

WITH families(value) AS (VALUES(2),(3),(4)),
arguments(name,x,y) AS (VALUES('real','0.0625','0.03125'),('complex','0.0625+0.015625i','0.03125-0.015625i'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'appell_family_native_' || value || '_' || name, 'appell_family_native',
       value || ';' || x || ';' || y, '0', 32 FROM families CROSS JOIN arguments;

WITH families(value) AS (VALUES(2),(3),(4)), precisions(digits) AS (VALUES(80),(300))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'appell_family_terminate_' || value || '_' || digits, 'appell_family_terminate',
       value || ';2;3', '0', digits FROM families CROSS JOIN precisions;

INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision) VALUES
    ('appell_family_outside_f2','appell_family_reject','2;0.75;0.75','0',80),
    ('appell_family_outside_f3','appell_family_reject','3;1.125;0.125','0',80),
    ('appell_family_outside_f4','appell_family_reject','4;0.3;0.3','0',80),
    ('appell_family_opposing_f3','appell_family','3;0.125;-0.125','0',300);

WITH precisions(digits) AS (VALUES(300),(1234)), powers(value) AS (VALUES(1),(2),(3),(4)),
cases(name, input, stop) AS (VALUES
    ('real', '0.5', '96'),
    ('complex', '0.75+0.125i', '96'),
    ('conjugate', '0.75-0.125i', '96'),
    ('near_pole', '0.00000095367431640625+0.00000095367431640625i', '96'),
    ('imaginary_dominant', '0.125+32i', '96'),
    ('long', '2.25+0.125i', '714'),
    ('last_block', '90.25+0.125i', '96'),
    ('empty', '100+0.125i', '96'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT 'polygamma_blocks_' || name || '_' || powers.value || '_' || digits,
       'polygamma_blocks', input || ';' || powers.value || ';' || stop, '0', digits
FROM cases CROSS JOIN powers CROSS JOIN precisions;

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('polygamma_blocks_low_precision', 'polygamma_blocks_reject', '0.5;2;96', '0', 80),
    ('polygamma_blocks_negative', 'polygamma_blocks_reject', '-0.5;2;96', '0', 300),
    ('polygamma_blocks_imaginary', 'polygamma_blocks_reject', '0.5i;2;96', '0', 300),
    ('polygamma_blocks_zero', 'polygamma_blocks_reject', '0;2;96', '0', 300),
    ('polygamma_blocks_zero_power', 'polygamma_blocks_reject', '0.5;0;96', '0', 300),
    ('polygamma_blocks_high_power', 'polygamma_blocks_reject', '0.5;5;96', '0', 300),
    ('polygamma_blocks_zero_limit', 'polygamma_blocks_reject', '0.5;2;0', '0', 300),
    ('polygamma_blocks_high_limit', 'polygamma_blocks_reject', '0.5;2;65537', '0', 300);

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
cases(name, input) AS (VALUES
    ('real', '0.5;1;1;2.5;0.25;0.3125'),
    ('complex', '0.5+0.125i;1;1;2.5+0.125i;0.2+0.125i;0.3+0.125i'),
    ('conjugate', '0.5-0.125i;1;1;2.5-0.125i;0.2-0.125i;0.3-0.125i'),
    ('alternating', '0.5;1;1;2.5;-0.3125;0.25'),
    ('close', '0.5+0.125i;1;1;2.5+0.125i;0.25+0.125i;0.2509765625+0.125i'),
    ('eight', '0.5+0.125i;1;1;8.5+0.125i;0.25+0.125i;0.3125+0.0625i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT 'appell_precision_distinct_' || name || '_' || digits, 'appell_partial_fraction', input, '0', digits
FROM cases CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
cases(name, operation, input) AS (VALUES
    ('appell_precision_equal_real', 'appell_equal', '0.5;0.75;1.25;2.5;0.25;0.25'),
    ('appell_precision_equal_complex', 'appell_equal',
        '0.5+0.125i;0.75+0.125i;1.25-0.125i;2.5+0.125i;0.25+0.125i;0.25+0.125i'),
    ('appell_precision_equal_conjugate', 'appell_equal',
        '0.5-0.125i;0.75-0.125i;1.25+0.125i;2.5-0.125i;0.25-0.125i;0.25-0.125i'),
    ('appell_precision_equal_alternating', 'appell_equal', '0.5;0.75;1.25;2.5;-0.3125;-0.3125'),
    ('appell_precision_equal_negative_complex', 'appell_equal',
        '0.5+0.125i;0.75+0.125i;1.25-0.125i;2.5+0.125i;-0.25+0.125i;-0.25+0.125i'),
    ('appell_precision_equal_cancellation', 'appell_equal',
        '0.5+0.125i;-3+0.125i;3.5-0.125i;2.5+0.125i;0.25+0.125i;0.25+0.125i'),
    ('appell_precision_equal_zero', 'appell_equal', '0.5;0.75;-0.75;2.5;0.25;0.25'),
    ('appell_precision_equal_eight', 'appell_equal', '0.5;0.75;1.25;8.5;0.25;0.25'),
    ('appell_precision_radius_limit', 'appell_reduced', '0.5;2.5;0;2.5;0.4375;0.125'),
    ('appell_precision_radius_above', 'appell_reduced', '0.5;2.5;0;2.5;0.453125;0.125'),
    ('appell_precision_parameter_limit', 'appell_reduced', '1;8;0;8;0.3125;0.125'),
    ('appell_precision_contraction_fallback', 'appell_reduced', '0.5;2.5;0;2.5;0.4;0.4'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, operation, input, '0', digits FROM cases CROSS JOIN precisions;

WITH precisions(name, digits) AS (VALUES('maximum',2465),('above',2490)),
cases(name, input) AS (VALUES
    ('real', '0.5;0.75;1.25;2.5;0.25;0.25'),
    ('complex', '0.5+0.125i;0.75+0.125i;1.25-0.125i;2.5+0.125i;0.25+0.125i;0.25+0.125i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT 'appell_precision_' || cases.name || '_' || precisions.name, 'appell_equal', input, '0', digits
FROM cases CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
cases(name, operation, input) AS (VALUES
    ('clausen_blocks_real', 'clausen_reference', '0.75'),
    ('clausen_blocks_real_lower_boundary', 'clausen_reference', '0.125'),
    ('clausen_blocks_real_upper_boundary', 'clausen_reference', '0.875'),
    ('clausen_blocks_real_negative', 'clausen_reference', '-0.75'),
    ('clausen_blocks_complex', 'clausen_reference', '0.75+0.125i'),
    ('clausen_blocks_conjugate', 'clausen_reference', '0.75-0.125i'),
    ('clausen_blocks_negative', 'clausen_reference', '-0.75+0.125i'),
    ('clausen_blocks_lower_boundary', 'clausen_reference', '0.125+0.5i'),
    ('clausen_blocks_upper_boundary', 'clausen_reference', '0.875+0.5i'),
    ('clausen_blocks_fallback', 'clausen_reference', '1+0.125i'),
    ('appell_rising_real', 'appell_reduced', '0.5;2.5;0;2.5;0.25;0.375'),
    ('appell_rising_complex', 'appell_reduced', '0.5+0.125i;2.5+0.125i;0;2.5+0.125i;0.25+0.125i;0.375'),
    ('appell_rising_eight', 'appell_reduced', '0.5+0.125i;8.5+0.125i;0;8.5+0.125i;0.25+0.125i;0.375'),
    ('appell_rising_noncompact', 'appell_reduced', '0.7+0.1i;2.7+0.1i;0;2.7+0.1i;0.25+0.125i;0.375'),
    ('appell_rising_negative', 'appell_reduced', '-0.5+0.125i;2.5+0.125i;0;2.5+0.125i;0.25+0.125i;0.375'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, operation, input, '0', digits FROM cases CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
cases(name, input) AS (VALUES
    ('gamma_split_real', '2.5;1.5'),
    ('gamma_split_complex', '2.5+0.125i;1.5+0.25i'),
    ('gamma_split_conjugate', '2.5-0.125i;1.5-0.25i'),
    ('gamma_split_alternating', '2.5;-1.5+0.25i'),
    ('gamma_split_order_minimum', '0.125+0.125i;1.5+0.25i'),
    ('gamma_split_order_below', '0.0625+0.125i;1.5+0.25i'),
    ('gamma_split_order_maximum', '16+0.125i;7.5+0.125i'),
    ('gamma_split_order_above', '16.125+0.125i;7.5+0.125i'),
    ('gamma_split_imaginary_maximum', '2.5+1i;1.5+0.25i'),
    ('gamma_split_imaginary_above', '2.5+1.125i;1.5+0.25i'),
    ('gamma_split_argument_maximum', '2.5;8'),
    ('gamma_split_argument_above', '2.5;8.125'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, 'gamma_lower_reference', input, '0', digits FROM cases CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
cases(name, input) AS (VALUES
    ('polylog_blocks_real', '2;0.75'),
    ('polylog_blocks_negative', '2;-0.75'),
    ('polylog_blocks_complex', '2;0.5+0.125i'),
    ('polylog_blocks_conjugate', '2;-0.5-0.125i'),
    ('polylog_blocks_small', '2;0.0009765625+0.000244140625i'),
    ('polylog_blocks_near_boundary', '2;0.875+0.125i'),
    ('polylog_blocks_fallback', '2;0.875+0.25i'),
    ('polylog_blocks_order_three', '3;0.5+0.125i'),
    ('polylog_blocks_real_order_three', '3;0.75'),
    ('polylog_blocks_order_seven', '7;-0.5+0.125i'),
    ('polylog_blocks_order_limit', '32;0.5+0.125i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, 'polylog_reference', input, '0', digits FROM cases CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(300),(1234)), orders(value) AS (VALUES(3),(64),(65))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT 'polygamma_half_coefficient_' || orders.value || '_' || digits,
       'polygamma_half', orders.value, '0', digits FROM orders CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
cases(name, operation, input) AS (VALUES
    ('trigamma_reflection_centre', 'trigamma_reflection', '0.5+0.125i'),
    ('trigamma_reflection_shifted', 'trigamma_reflection', '0.75+0.125i'),
    ('tetragamma_reflection_centre', 'tetragamma_reflection', '0.5+0.125i'),
    ('tetragamma_reflection_shifted', 'tetragamma_reflection', '0.75+0.125i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, operation, input, '0', digits FROM cases CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(300),(1234)),
orders(name, value) AS (VALUES('negative_eight','-8'),('negative_four','-4'),('zero','0'),('two','2'),('eight','8')),
offsets(name, value) AS (VALUES('real','0.75'),('complex','0.75+0.125i'),('conjugate','0.75-0.125i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT 'zatahp_integer_reference_' || orders.name || '_' || offsets.name || '_' || digits,
       'zatahp_reference', orders.value || ';' || offsets.value, '0', digits
FROM orders CROSS JOIN offsets CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
cases(name, operation, input) AS (VALUES
    ('erfinv_reflected', 'erfinv', '-0.875'),
    ('erfinv_conjugate', 'erfinv', '0.5-0.125i'),
    ('erfinv_imaginary', 'erfinv', '0.125i'),
    ('erfinv_near_endpoint', 'erfinv', '0.999999999999999999999999999999'),
    ('erfinv_near_negative_endpoint', 'erfinv', '-0.999999999999999999999999999999'),
    ('erfinv_near_complex_endpoint', 'erfinv', '0.999999999999999999999999999999+1e-31i'),
    ('erfcinv_reflected', 'erfcinv', '1.875'),
    ('erfcinv_conjugate', 'erfcinv', '0.5-0.125i'),
    ('erfcinv_near_two', 'erfcinv', '1.999999999999999999999999999999'),
    ('erfcinv_near_two_complex', 'erfcinv', '1.999999999999999999999999999999-1e-31i'),
    ('erfcinv_complex_tail', 'erfcinv', '1e-40+1.25e-41i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, operation, input, input, digits FROM cases CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
cases(name, input) AS (VALUES
    ('lerch_integer_real', '0.3125;-15;0.375'),
    ('lerch_integer_complex', '0.3125+0.125i;-15;0.375+0.125i'),
    ('lerch_integer_conjugate', '0.3125-0.125i;-15;0.375-0.125i'),
    ('lerch_integer_alternating', '-0.5+0.125i;-8;0.375+0.125i'),
    ('lerch_integer_upper_offset', '0.3125+0.125i;-15;-15.75+0.125i'),
    ('lerch_integer_lower_offset', '0.3125-0.125i;-15;-15.75-0.125i'),
    ('lerch_integer_zero_order', '0.3125+0.125i;0;0.375+0.125i'),
    ('lerch_integer_linear', '0.3125+0.125i;-1;0.375+0.125i'),
    ('lerch_integer_wide_input', '0.3+0.1i;-15;0.7+0.2i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, 'lerch_integer_reference', input, '0', digits FROM cases CROSS JOIN precisions;

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('lerch_integer_maximum_order', 'lerch_integer_reference', '0.3125+0.125i;-64;0.375+0.125i', '0', 300),
    ('lerch_integer_maximum_radius', 'lerch_integer_reference', '0.9375;-64;0.375', '0', 80),
    ('lerch_integer_long_binary_denominator', 'lerch_integer_reference', '0.3125+5.42101086242752217003726400434970855712890625e-20i;-15;0.375', '0', 300),
    ('lerch_integer_general_small_component', 'lerch_integer_reference', '0.3125+8.2718061255302767487140869206996285356581211090087890625e-25i;-15;0.375', '0', 300),
    ('lerch_integer_exact_300', 'lerch_integer_exact', '15', '0', 300),
    ('lerch_integer_exact_1234', 'lerch_integer_exact', '15', '0', 1234),
    ('lerch_integer_reject_degree', 'lerch_integer_reject', '0.3125;0.375;65', '0', 300),
    ('lerch_integer_reject_radius', 'lerch_integer_reject', '0.96875;0.375;15', '0', 300),
    ('lerch_integer_reject_offset', 'lerch_integer_reject', '0.3125;17;15', '0', 300),
    ('lerch_integer_reject_zero', 'lerch_integer_reject', '0;0;1', '0', 300),
    ('lerch_integer_reject_cancellation', 'lerch_integer_reject', '-0.5;1/3;1', '0', 300),
    ('lerch_integer_fallback_radius', 'lerch_reference', '0.96875;-3;0.375', '0', 80),
    ('lerch_integer_fallback_order', 'lerch_reference', '0.3125;-65;0.375', '0', 300);

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('lerch_integer_fallback_complex_short', 'lerch_reference', '0.3125+0.125i;-65;0.375+0.125i', '0', 34),
    ('lerch_integer_fallback_complex_radius', 'lerch_reference', '0.96875+0.00390625i;-3;0.375+0.125i', '0', 80),
    ('lerch_integer_fallback_offset', 'lerch_reference', '0.3125;-15;17', '0', 300),
    ('lerch_integer_fallback_complex_offset', 'lerch_reference', '0.3125+0.125i;-15;17+0.125i', '0', 300);

WITH precisions(digits) AS (VALUES(310),(1234)),
cases(name, input) AS (VALUES
    ('zeta_tail_real', '2.25;576.375'),
    ('zeta_tail_complex', '2.25+0.125i;576.375+0.125i'),
    ('zeta_tail_conjugate', '2.25-0.125i;576.375-0.125i'),
    ('zeta_tail_integer', '2;576.375'),
    ('zeta_tail_zero', '0;576.375'),
    ('zeta_tail_negative_order', '-0.25+0.125i;576.375+0.125i'),
    ('zeta_tail_large_order', '15+1i;576.375+0.125i'),
    ('zeta_tail_imaginary_order', '2+10i;576.375+0.125i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, 'zeta_tail_reference', input, '0', digits FROM cases CROSS JOIN precisions;

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('zeta_tail_maximum_precision', 'zeta_tail_reference', '2.25+0.125i;1200.375+0.125i', '0', 2465),
    ('zeta_tail_reject_precision', 'zeta_tail_reject', '2.25;576.375', '0', 80),
    ('zeta_tail_reject_order', 'zeta_tail_reject', '17;576.375', '0', 310),
    ('zeta_tail_reject_endpoint', 'zeta_tail_reject', '2.25;32.375', '0', 310),
    ('zeta_tail_reject_sector', 'zeta_tail_reject', '2.25;576.375+256i', '0', 310),
    ('zeta_tail_reject_state', 'zeta_tail_reject', '-8;576.375', '0', 310),
    ('zeta_tail_reject_pole', 'zeta_tail_reject', '1;576.375', '0', 310),
    ('zeta_tail_budget_exhausted', 'zeta_tail_budget', '2.25+0.125i;576.375+0.125i', '0', 1234),
    ('zeta_blocks_late_zero', 'zeta_blocks', '-15;1.375;159', '0', 1234),
    ('zeta_blocks_early_zero', 'zeta_blocks', '-1;1.375;159', '0', 1234),
    ('lerch_blocks_large_order_1234', 'lerch_blocks_reference', '0.3125+0.125i;15+0.25i;0.375+0.125i', '0', 1234),
    ('lerch_blocks_negative_order_1234', 'lerch_blocks_reference', '0.3125+0.125i;-15+0.25i;0.375+0.125i', '0', 1234),
    ('lerch_blocks_minimum_precision', 'lerch_blocks_reference', '-0.625+0.125i;0.75+0.125i;0.75-0.125i', '0', 155),
    ('lerch_blocks_maximum_precision', 'lerch_blocks_reference', '0.3125+0.125i;2+0.125i;1.375+0.125i', '0', 2465),
    ('lerch_blocks_negative_maximum_precision', 'lerch_blocks_reference', '0.3125-0.125i;-15-0.25i;0.375-0.125i', '0', 2465);

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('lerch_real_negative_integer_1234', 'lerch_reference', '0.3125;-15;0.375', '0', 1234);

WITH precisions(digits) AS (VALUES(310),(1234)),
cases(name, input) AS (VALUES
    ('zeta_blocks_real', '2.25;1.375;159'),
    ('zeta_blocks_count', '2.25;1.375;160'),
    ('zeta_blocks_complex', '2.25+0.125i;1.375+0.125i;159'),
    ('zeta_blocks_conjugate', '2.25-0.125i;1.375-0.125i;159'),
    ('zeta_blocks_negative_integer', '-2;1.375;159'),
    ('zeta_blocks_negative_order', '-2.25+0.125i;1.375+0.125i;159'),
    ('zeta_blocks_zero_order', '0;1.375;159'),
    ('zeta_blocks_large_order', '15+4i;0.25+0.125i;159'),
    ('zeta_blocks_imaginary_offset', '2.25+0.125i;0.25+15i;159'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, 'zeta_blocks', input, '0', digits FROM cases CROSS JOIN precisions;

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('zeta_blocks_minimum_count', 'zeta_blocks', '2.25+0.125i;1.375+0.125i;64', '0', 310),
    ('zeta_blocks_maximum_count', 'zeta_blocks', '2.25+0.125i;1.375+0.125i;4096', '0', 310),
    ('zeta_blocks_reject_precision', 'zeta_blocks_reject', '2.25;1.375;128', '0', 64),
    ('zeta_blocks_reject_offset', 'zeta_blocks_reject', '2.25;0.125;128', '0', 310),
    ('zeta_blocks_reject_order', 'zeta_blocks_reject', '17;1.375;128', '0', 310),
    ('zeta_blocks_reject_short', 'zeta_blocks_reject', '2.25;1.375;32', '0', 310),
    ('zeta_blocks_reject_long', 'zeta_blocks_reject', '2.25;1.375;4097', '0', 310);

WITH precisions(digits) AS (VALUES(64),(300),(1234)),
cases(name, operation, input) AS (VALUES
    ('paired_zeta_real', 'zeta_pair', '2.25'),
    ('paired_zeta_complex', 'zeta_pair', '2.25+0.125i'),
    ('paired_zeta_negative', 'zeta_pair', '-2.25'),
    ('paired_zeta_near_pole', 'zeta_pair', '1.0009765625'),
    ('gamma_log_turns_upper', 'lgamma_turns', '0.75+8.125i'),
    ('gamma_log_turns_lower', 'lgamma_turns', '-2.75-8.125i'),
    ('lerch_real_integer', 'lerch_reference', '0.5;2;0.75'),
    ('lerch_real_fractional', 'lerch_reference', '0.5;1.25;0.75'),
    ('lerch_real_alternating', 'lerch_reference', '-0.5;1.25;0.75'),
    ('lerch_real_negative_order', 'lerch_reference', '-0.5;-3.5;0.75'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, operation, input, '0', digits FROM cases CROSS JOIN precisions;

WITH precisions(digits) AS (VALUES(64),(300)),
cases(name, input) AS (VALUES
    ('lerch_reference_complex', '0.5+0.125i;1.25+0.125i;0.75+0.125i'),
    ('lerch_reference_conjugate', '0.5-0.125i;1.25-0.125i;0.75-0.125i'),
    ('lerch_reference_negative_order', '0.5+0.125i;-3.5+0.125i;0.75+0.125i'),
    ('lerch_reference_alternating', '-0.5+0.125i;1.25+0.125i;0.75+0.125i'),
    ('lerch_reference_lower_cut', '0.5+0.125i;1.25+0.125i;-0.75-0.125i'),
    ('lerch_reference_precision_retry', '0.5+0.125i;-100.5+0.125i;0.75+0.125i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, 'lerch_reference', input, '0', digits FROM cases CROSS JOIN precisions;

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('lerch_reference_complex_1234', 'lerch_reference', '0.5+0.125i;1.25+0.125i;0.75+0.125i', '0', 1234);

WITH precisions(digits) AS (VALUES(64),(300),(1234)),
cases(name, input) AS (VALUES
    ('gamma_inverse_conjugate', '9.5-0.125i'),
    ('gamma_inverse_shifted', '4+0.5i'))
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, 'gamma_inverse_complex', input, '0', digits FROM cases CROSS JOIN precisions;
-- Independent full-width references cover both hypergeometric kernels and their ordinary-series fallbacks.
WITH precisions(digits) AS (VALUES(80),(180),(300),(1234)), cases(name,operation,input) AS (VALUES
    ('exponential_real','pfq_0f0_reference','0.7'),
    ('exponential_complex','pfq_0f0_reference','0.7+0.125i'),
    ('exponential_outside_reduction','pfq_0f0_reference','8.125'),
    ('binomial_real','pfq_1f0_reference','0.7;0.3'),
    ('binomial_complex','pfq_1f0_reference','0.7+0.125i;0.3-0.125i'),
    ('binomial_negative_argument','pfq_1f0_reference','1.25+0.125i;-0.625'),
    ('kummer_real','pfq_1f1_reference','0.7;2.5;0.3'),
    ('kummer_complex','pfq_1f1_reference','0.7+0.125i;2.5+0.125i;0.3+0.125i'),
    ('kummer_real_lower','pfq_1f1_reference','0.7+0.125i;2.5;0.3+0.125i'),
    ('kummer_conjugate','pfq_1f1_reference','0.7-0.125i;2.5-0.125i;0.3-0.125i'),
    ('kummer_negative_argument','pfq_1f1_reference','0.7+0.125i;2.5+0.125i;-3+0.125i'),
    ('kummer_boundary','pfq_1f1_reference','0.125+1i;16+1i;8'),
    ('kummer_cancellation','pfq_1f1_reference','16+1i;0.125-1i;-8'),
    ('kummer_outside_argument','pfq_1f1_reference','0.7+0.125i;2.5+0.125i;8.125'),
    ('kummer_negative_upper','pfq_1f1_reference','-0.25+0.125i;2.5;0.3'),
    ('kummer_negative_lower','pfq_1f1_reference','0.7;-0.25+0.125i;0.3'),
    ('kummer_zero_upper','pfq_1f1_reference','0;2.5;0.3'),
    ('kummer_zero_argument','pfq_1f1_reference','0.7;2.5;0'),
    ('gauss_real','pfq_2f1_reference','0.7;1.25;2.5;0.3'),
    ('gauss_complex','pfq_2f1_reference','0.7+0.125i;1.25-0.125i;2.5+0.125i;0.3+0.125i'),
    ('gauss_split_boundary','pfq_2f1_reference','0.7;1.25;2.5;0.625'),
    ('gauss_outside_split','pfq_2f1_reference','0.7;1.25;2.5;0.75'),
    ('bessel_entire','pfq_0f1_reference','1.25+0.125i;0.7-0.125i'),
    ('balanced_entire','pfq_2f2_reference','0.7+0.125i;1.25;2.5-0.125i;3.5;0.3+0.125i'),
    ('cubic_balanced','pfq_3f2_reference','0.7;1.25+0.125i;1.5;2.5;3.5-0.125i;0.3'),
    ('lower_zero_pole','pfq_pole','0.7;0;0.3'),
    ('lower_negative_pole','pfq_pole','0.7;-2;0.3'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'pfq_split_' || name || '_' || digits, operation, input, '0', digits
FROM precisions CROSS JOIN cases;

INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision) VALUES
    ('pfq_split_upper_work_limit','pfq_1f1_reference','0.7+0.125i;2.5+0.125i;0.3+0.125i','0',5000);

-- The split uses a=1/2 and the squared argument; test its working-size and |z|^2=8 boundaries independently.
WITH precisions(digits) AS (VALUES(150),(180),(300),(1234)), operations(value) AS (VALUES('erf'),('erfc')),
arguments(name,input) AS (VALUES
    ('tiny','0.0009765625+0.0009765625i'),
    ('reflected','-0.75-0.125i'),
    ('conjugate','0.75-0.125i'),
    ('imaginary','2.75i'),
    ('boundary','2+2i'),
    ('outside','2+2.125i'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'error_split_' || value || '_' || name || '_' || digits, value, input, '0', digits
FROM precisions CROSS JOIN operations CROSS JOIN arguments;

WITH precisions(digits) AS (VALUES(80),(300),(1234)),
operations(value) AS (VALUES('erfinv_reference'),('erfcinv_reference')),
arguments(name,input) AS (VALUES('moderate','0.5+0.125i'),('reflected','-0.75+0.125i'),
    ('endpoint','0.875+0.03125i'),('conjugate','0.5-0.125i'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'error_split_' || value || '_' || name || '_' || digits, value, input, '0', digits
FROM precisions CROSS JOIN operations CROSS JOIN arguments;

WITH precisions(digits) AS (VALUES(80),(300),(1234)), arguments(name,input) AS (VALUES
    ('real_left','0.3;0.7+0.125i'),
    ('real_right','0.7+0.125i;0.3'),
    ('both_real','0.3;-0.7'),
    ('zero_scalar','0;0.7-0.125i'),
    ('tiny_component','0.7+1e-200i;-0.3'))
INSERT OR IGNORE INTO number_cases(name,operation,input,expected,precision)
SELECT 'guarded_scalar_' || name || '_' || digits, 'guarded_scalar_product', input, '0', digits
FROM precisions CROSS JOIN arguments;

WITH precisions(digits) AS (VALUES(34),(80),(300),(1234)),
cases(name, operation, input, expected) AS (VALUES
    ('erf_complex', 'erf', '0.5+0.125i', '0'),
    ('erf_reflected', 'erf', '-0.5+0.125i', '0'),
    ('erf_imaginary', 'erf', '2i', '0'),
    ('erf_cancellation', 'erf', '4+0.125i', '0'),
    ('erfc_complex', 'erfc', '0.5+0.125i', '0'),
    ('erfinv_real', 'erfinv', '0.5', '0.5'),
    ('erfinv_complex', 'erfinv', '0.5+0.125i', '0.5+0.125i'),
    ('erfcinv_real', 'erfcinv', '0.5', '0.5'),
    ('erfcinv_tiny', 'erfcinv', '1e-100', '1e-100'),
    ('erfcinv_complex', 'erfcinv', '0.5+0.125i', '0.5+0.125i'),
    ('bessel_complex', 'bessel_half', '0.75+0.125i', '0'),
    ('bessel_negative_bank', 'bessel_half', '-0.75+0.125i', '0'),
    ('bessel_k_wronskian_zero', 'bessel_k', '0;0.75+0.125i', '0'),
    ('bessel_k_wronskian_integer', 'bessel_k', '3;0.75', '0'),
    ('bessel_k_wronskian_upper', 'bessel_k', '2;-0.75+0.125i', '0'),
    ('bessel_k_wronskian_lower', 'bessel_k', '2;-0.75-0.125i', '0'),
    ('bessel_k_wronskian_large', 'bessel_k', '2;15+0.125i', '0'),
    ('chi_complex', 'chi', '2;0.75+0.125i', '0'),
    ('chi_real', 'chi', '2;0.75', '0'),
    ('chi_real_negative', 'chi', '5;-0.75', '0'),
    ('chi_negative', 'chi', '5;-0.5+0.125i', '0'),
    ('chi_near_cutoff', 'chi', '2;0.94+0.02i', '0'),
    ('chi_continuation', 'chi', '2;0.97+0.01i', '0'),
    ('chi_large_order', 'chi_limit', '10000;0.5', '0.5'),
    ('dilog_diagonal', 'dilog_diagonal', '0.5+0.5i', '0'),
    ('polylog_trilog_half', 'polylog_half', '3', '0'),
    ('polylog_large_order', 'polylog_limit', '10000;0.5', '0.5'),
    ('gammainv_positive', 'gammainv', '9.5', '0'),
    ('gammainv_lower_branch', 'gammainv', '0.9', '0'),
    ('gammainv_near_minimum', 'gammainv', '0.885603194411', '0'),
    ('gammainv_exact', 'gammainv', '1', '0'),
    ('gammainv_large', 'gammainv', '1e1000', '0'),
    ('lommel_identity', 'lommel', '0.75+0.125i', '0'),
    ('lommel_general', 'lommel_recurrence', '0.5+0.125i;0.75+0.125i;1.25+0.125i', '0'),
    ('appell_product_real', 'appell_product', '0.5;0.75;1.25;0.5;0.25;0.375', '0'),
    ('appell_product_complex', 'appell_product',
        '0.5+0.125i;0.75+0.125i;1.25+0.125i;0.5+0.125i;0.25+0.125i;0.375+0.125i', '0'),
    ('appell_log_real', 'appell_log', '1;1;1;2;0.25;0.375', '0'),
    ('appell_log_complex', 'appell_log', '1;1;1;2;0.25+0.125i;0.375+0.125i', '0'),
    ('appell_product_full_real', 'appell_product', '0.7;0.75;1.25;0.7;-0.25;0.375', '0'),
    ('appell_product_full_complex', 'appell_product',
        '0.7+0.1i;0.75+0.125i;1.25+0.125i;0.7+0.1i;-0.25+0.125i;0.375-0.125i', '0'),
    ('appell_product_negative_complex', 'appell_product',
        '-0.5+0.125i;0.75+0.125i;1.25+0.125i;-0.5+0.125i;0.25+0.125i;0.375+0.125i', '0'),
    ('appell_product_large_dyadic', 'appell_product', '65536.125;0.75;1.25;65536.125;0.25;0.375', '0'),
    ('appell_product_wide_components', 'appell_product',
        '1e20+0.125i;0.75+0.125i;1.25+0.125i;1e20+0.125i;0.25+0.125i;0.375+0.125i', '0'),
    ('appell_log_near_edge', 'appell_log', '1;1;1;2;0.75;0.9375', '0'),
    ('appell_log_cancellation', 'appell_log', '1;1;1;2;-0.5+0.125i;0.5-0.125i', '0'),
    ('appell_linear_real', 'appell_linear', '-1;0.75;1.25;-2.5;0.25;0.375', '0'),
    ('appell_linear_complex', 'appell_linear',
        '-1;0.75+0.125i;1.25+0.125i;-2.5+0.125i;0.25+0.125i;0.375+0.125i', '0'),
    ('appell_quadratic_real', 'appell_quadratic', '-2;0.75;1.25;-2.5;0.25;0.375', '0'),
    ('appell_quadratic_complex', 'appell_quadratic',
        '-2;0.75+0.125i;1.25+0.125i;-2.5+0.125i;0.25+0.125i;0.375+0.125i', '0'),
    ('appell_pole', 'appell_nan', '1;0.75;1.25;-2;0.25;0.375', '0'),
    ('appell_domain_real', 'appell_nan', '0.5;0.75;1.25;0.5;1;0.375', '0'),
    ('appell_domain_complex', 'appell_nan', '0.5;0.75;1.25;0.5;0.9+0.5i;0.375', '0'),
    ('normal_cdf_complex', 'normal_cdf', '0.75+0.125i', '0'),
    ('normal_pdf_complex', 'normal_pdf', '0.75+0.125i', '0'),
    ('normal_logpdf_complex', 'normal_logpdf', '0.75+0.125i', '0'),
    ('normal_tail_real', 'normal_tail', '-12', '1'),
    ('normal_tail_complex', 'normal_tail', '-12+0.125i', '1'),
    ('digamma_shift', 'digamma', '2.25+0.125i', '0'),
    ('trigamma_shift', 'trigamma', '2.25+0.125i', '0'),
    ('tetragamma_shift', 'tetragamma', '2.25+0.125i', '0'),
    ('polygamma_shift', 'polygamma', '2.25+0.125i', '0'),
    ('polygamma_exact', 'polygamma_value', '1', '0'),
    ('polygamma_half_first', 'polygamma_half', '1', '0'),
    ('polygamma_half_second', 'polygamma_half', '2', '0'),
    ('polygamma_half_tenth', 'polygamma_half', '10', '0'),
    ('clausen_catalan', 'clausen_catalan', '0.5', '0'),
    ('clausen_odd', 'clausen_odd', '3', '0'),
    ('zeta_even', 'zeta', '2', '0'),
    ('zeta_mpfr_small', 'zeta_reference', '0.75', '0'),
    ('zeta_mpfr_regular', 'zeta_reference', '2.25', '0'),
    ('zeta_mpfr_near_pole_left', 'zeta_reference', '0.999999999068677425384521484375', '0'),
    ('zeta_mpfr_near_pole_right', 'zeta_reference', '1.000000000931322574615478515625', '0'),
    ('zeta_mpfr_upper', 'zeta_reference', '63.5', '0'),
    ('zeta_mpfr_fallback', 'zeta_reference', '64.5', '0'),
    ('zeta_mpfr_negative', 'zeta_reference', '-2.25', '0'),
    ('zeta_functional_positive', 'zeta_reflection', '0.75+2i', '0'),
    ('zeta_functional_negative', 'zeta_reflection', '-2.25+4i', '0'),
    ('zetap_functional_positive', 'zetap_reflection', '0.75+2i', '0'),
    ('zetap_functional_negative', 'zetap_reflection', '-2.25+4i', '0'),
    ('zetap_zero', 'zetap', '0', '0'),
    ('zetah_shift_real', 'zetah', '2.25;0.75', '0'),
    ('zetah_shift_complex', 'zetah', '2.25+0.125i;0.75+0.125i', '0'),
    ('zatahp_shift_real', 'zatahp', '2.25;0.75', '0'),
    ('zatahp_shift_complex', 'zatahp', '2.25+0.125i;0.75+0.125i', '0'),
    ('zatahp_at_zero', 'zatahp_zero', '0.75', '0'),
    ('zatahp_negative_integer', 'zatahp', '-4;0.75+0.125i', '0'),
    ('zatahp_later_termination', 'zatahp', '-8;0.75+0.125i', '0'),
    ('zatahp_high_imaginary', 'zatahp', '0.75+64i;0.75+0.125i', '0'),
    ('zetah_zero_order', 'zetah_value', '0;0.75+0.125i', '-0.25-0.125i'),
    ('zetah_negative_order', 'zetah_negative_one', '0.75+0.125i', '0'),
    ('zetah_trivial_zero', 'zetah_value', '-8;1', '0'),
    ('zetah_later_termination', 'zetah', '-8;0.75+0.125i', '0'),
    ('zetah_negative_offset_upper', 'zetah', '2.25+0.125i;-2.75+0.125i', '0'),
    ('zetah_negative_offset_lower', 'zetah', '2.25+0.125i;-2.75-0.125i', '0')
)
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, operation, input, expected, digits FROM cases CROSS JOIN precisions;

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('zeta_mpfr_above_cache_range', 'zeta_reference', '2.25', '0', 2500),
    ('qc_erf_complex', 'qc_erf', '0.5+0.125i', '0', 34),
    ('qc_erfcinv_complex', 'qc_erfcinv', '0.5+0.125i', '0.5+0.125i', 34),
    ('qc_bessel_complex', 'qc_bessel_half', '0.75+0.125i', '0', 34),
    ('qc_lommel_complex', 'qc_lommel', '0.75+0.125i', '0', 34),
    ('qf_normal_tail', 'qf_normal_tail', '-12', '1', 34);

WITH precisions(digits) AS (VALUES (64), (300), (1234)),
cases(name, input) AS (VALUES
    ('zetah_reference_unit', '2.25;1'),
    ('zetah_reference_half', '0.75;0.5'),
    ('zetah_reference_near_pole', '1.000000000931322574615478515625;0.5'),
    ('zetah_reference_negative', '-2.25;0.5')
)
INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision)
SELECT name || '_' || digits, 'zetah_reference', input, '0', digits FROM cases CROSS JOIN precisions;

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('double_zeta_positive', 'double_zeta', '2.25', '0', 19),
    ('double_zeta_negative', 'double_zeta', '-2.25', '0', 19),
    ('double_zeta_near_pole', 'double_zeta', '1.125', '0', 18),
    ('double_zetap_positive', 'double_zetap', '2.25', '0', 19),
    ('double_zetap_negative', 'double_zetap', '-2.25', '0', 19),
    ('double_zetah', 'double_zetah', '2.25;0.75', '0', 19),
    ('double_zatahp', 'double_zatahp', '2.25;0.75', '0', 19),
    ('double_clausen_small', 'double_clausen', '0.75', '0', 19),
    ('double_clausen_reflected', 'double_clausen', '2.5', '0', 19);

WITH precisions(digits) AS (VALUES(34),(80),(300),(1234)),
cases(name, operation, input) AS (VALUES
    ('reciprocal_asin_upper', 'acosec', '2.5+0.125i'),
    ('reciprocal_asin_lower', 'acosec', '-0.5-0.125i'),
    ('reciprocal_asin_imaginary', 'acosec', '0.125i'),
    ('reciprocal_asin_small_component', 'acosec', '0.5+1e-80i'),
    ('reciprocal_acos_upper', 'asec', '2.5+0.125i'),
    ('reciprocal_acos_lower', 'asec', '-0.5-0.125i'),
    ('reciprocal_acos_imaginary', 'asec', '-0.125i'),
    ('reciprocal_acos_small_component', 'asec', '0.5-1e-80i'),
    ('gamma_native_recurrence', 'gamma_recurrence', '0.75+0.125i'),
    ('gamma_native_reflection', 'gamma_reflection', '-2.75+0.125i'),
    ('gamma_native_turns', 'gamma_recurrence', '0.75+8.125i'),
    ('gamma_native_inverse', 'gamma_inverse_complex', '9.5+0.125i'),
    ('gamma_native_inverse_lower', 'gamma_inverse_complex', '0.75-0.125i'),
    ('gamma_native_lower', 'gamma_lower_one', '0.75+0.125i'),
    ('gamma_native_upper', 'gamma_upper_one', '0.75+0.125i'),
    ('gamma_native_upper_large', 'gamma_upper_one', '30+0.125i'),
    ('gamma_native_regularised', 'gamma_regularised', '2.5+0.125i;0.75+0.125i'),
    ('gamma_native_recurrence_upper', 'gamma_upper_recurrence', '2.5+0.125i;0.75+0.125i'),
    ('gamma_fast_recurrence_upper', 'gamma_upper_recurrence', '2.3;1.4'),
    ('gamma_fast_regularised', 'gamma_regularised', '2.3;1.4'),
    ('hypergeometric_native_real', 'hypergeometric_exp', '0.75'),
    ('hypergeometric_exact_argument', 'hypergeometric_exact', '1'),
    ('hypergeometric_native_complex', 'hypergeometric_exp', '0.75+0.125i'),
    ('hypergeometric_native_binomial', 'hypergeometric_binomial', '1.25+0.125i;0.5+0.125i'),
    ('hypergeometric_native_polynomial', 'hypergeometric_terminating', '1.25+0.125i;2+0.125i'),
    ('hypergeometric_native_polynomial_zero', 'hypergeometric_terminating', '1.25+0.125i;1'),
    ('lerch_native_log', 'lerch_log', '0.5+0.125i'),
    ('lerch_exact_argument', 'lerch_exact', '2'),
    ('lerch_native_real', 'lerch_shift', '0.75;2;1.25'),
    ('lerch_native_complex', 'lerch_shift', '0.5+0.125i;1.25+0.125i;0.75+0.125i')
)
INSERT OR REPLACE INTO number_cases(name, operation, input, expected, precision)
SELECT cases.name || '_' || precisions.digits, operation, input, '0', precisions.digits
FROM cases CROSS JOIN precisions;

INSERT OR REPLACE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('inverse_erf_double_small', 'double_erfinv', '0.00001', '0', 20),
    ('inverse_erf_double', 'double_erfinv', '0.5', '0', 20),
    ('inverse_erf_double_negative', 'double_erfinv', '-0.875', '0', 20),
    ('inverse_erfc_double', 'double_erfcinv', '0.5', '0', 20),
    ('inverse_erfc_double_reflected', 'double_erfcinv', '1.875', '0', 20);

INSERT INTO test_case_runner(module, source, parent, table_name, operation) VALUES (
    'number.benchmark_regressions', 'tests/number/test_number_special_regressions.c',
    'tests.run_number_benchmark_regressions', 'number_cases', NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name, operation=excluded.operation;

CREATE TABLE IF NOT EXISTS number_conversion_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 32 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))
) WITHOUT ROWID;

INSERT INTO test_case_runner(module, source, parent, table_name, operation) VALUES (
    'number.real_complex_conversion', 'tests/number/test_number_backend_parity.c',
    'tests.run_number_real_complex_conversion_tests', 'number_conversion_cases', 'real_complex_conversion')
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name, operation=excluded.operation;
INSERT OR IGNORE INTO number_conversion_cases(name, operation, input, expected) VALUES
    ('complex_real_conversion_zero', 'real_complex_conversion', '0', '0'),
    ('complex_real_conversion_positive', 'real_complex_conversion', '0.125', '0.125'),
    ('complex_real_conversion_negative', 'real_complex_conversion', '-3.5', '-3.5'),
    ('complex_real_conversion_nonreal', 'real_complex_conversion', '0.125+0.25i', 'NAN'),
    ('complex_real_conversion_imaginary', 'real_complex_conversion', 'i', 'NAN');

INSERT OR IGNORE INTO number_cases(name, operation, input, expected, precision) VALUES
    ('lerch_blocks_complex_300', 'lerch_blocks_reference', '0.3125+0.125i;2+0.125i;1.375+0.125i', '0', 300),
    ('lerch_blocks_complex_1234', 'lerch_blocks_reference', '0.3125+0.125i;2+0.125i;1.375+0.125i', '0', 1234),
    ('lerch_blocks_conjugate_300', 'lerch_blocks_reference', '0.3125-0.125i;2-0.125i;1.375-0.125i', '0', 300),
    ('lerch_blocks_alternating_1234', 'lerch_blocks_reference', '-0.625+0.125i;0.75+0.125i;0.75-0.125i', '0', 1234),
    ('lerch_blocks_negative_order_300', 'lerch_blocks_reference', '0.5+0.125i;-3.5+0.125i;0.75+0.125i', '0', 300),
    ('lerch_blocks_imaginary_300', 'lerch_blocks_reference', '0.5i;1.25+0.125i;0.75-0.125i', '0', 300),
    ('lerch_blocks_upper_offset_300', 'lerch_blocks_reference', '0.5+0.125i;1.5+0.125i;-15.75+0.125i', '0', 300),
    ('lerch_blocks_lower_offset_300', 'lerch_blocks_reference', '0.5+0.125i;1.5+0.125i;-15.75-0.125i', '0', 300),
    ('lerch_blocks_near_unit_300', 'lerch_blocks_reference', '0.875+0.03125i;2.25+0.125i;1.125+0.125i', '0', 300),
    ('lerch_blocks_reject_precision', 'lerch_blocks_reject', '0.5;1.5;0.75', '0', 64),
    ('lerch_blocks_reject_radius', 'lerch_blocks_reject', '0.9375;1.5;0.75', '0', 300),
    ('lerch_blocks_reject_order', 'lerch_blocks_reject', '0.5;-100.5+0.125i;0.75', '0', 300),
    ('lerch_blocks_reject_offset', 'lerch_blocks_reject', '0.5;1.5;32.25+0.125i', '0', 300);

-- Signed rational inputs remain exact and accept one leading sign only.
CREATE TABLE IF NOT EXISTS number_parse_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 32 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))
) WITHOUT ROWID;
CREATE INDEX IF NOT EXISTS number_parse_cases_operation ON number_parse_cases(operation, name);
INSERT INTO test_case_runner(module, source, parent, table_name, operation) VALUES (
    'number.parse_rationals', 'tests/number/test_number_parse.c',
    'tests.run_number_parse_tests', 'number_parse_cases', 'parse_rational')
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name, operation=excluded.operation;
INSERT OR IGNORE INTO number_parse_cases(name, operation, input, expected) VALUES
    ('signed_ascii_fraction', 'parse_rational', '+1/3', '⅓'),
    ('signed_unicode_fraction', 'parse_rational', '+⅓', '⅓'),
    ('signed_stacked_fraction', 'parse_rational', '+³⁵⁵⁄₁₁₃', '³⁵⁵⁄₁₁₃'),
    ('stacked_ascii_slash_fraction', 'parse_rational', '³⁵⁵/₁₁₃', '³⁵⁵⁄₁₁₃'),
    ('negative_stacked_ascii_slash_fraction', 'parse_rational', '-¹⁷/₆', '-¹⁷⁄₆'),
    ('zero_vulgar_fraction', 'parse_rational', '↉', '0'),
    ('signed_complex_fraction', 'parse_rational', '1/3+2/5i', '⅓ + ⅖i'),
    ('negative_complex_fraction', 'parse_rational', '1/3-2/5i', '⅓ - ⅖i'),
    ('negative_ascii_fraction', 'parse_rational', '-1/3', '-⅓'),
    ('invalid_ascii_double_sign', 'parse_rational', '+-1/3', 'NAN'),
    ('invalid_ascii_repeated_plus', 'parse_rational', '++1/3', 'NAN'),
    ('invalid_unicode_double_sign', 'parse_rational', '+-⅓', 'NAN'),
    ('invalid_stacked_double_sign', 'parse_rational', '+-¹⁄₃', 'NAN'),
    ('invalid_fraction_empty_numerator', 'parse_rational', '+/3', 'NAN'),
    ('invalid_signed_fraction_zero_denominator', 'parse_rational', '+1/0', 'NAN');

INSERT INTO test_case_runner(module, source, parent, table_name, operation) VALUES (
    'number.parse_constants', 'tests/number/test_number_parse.c',
    'tests.run_number_parse_tests', 'number_parse_cases', 'parse_constant')
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name, operation=excluded.operation;
INSERT INTO number_parse_cases(name, operation, input, expected) VALUES
    ('constant_positive_inf', 'parse_constant', '+inf', 'inf'),
    ('constant_positive_infinity', 'parse_constant', '+infinity', 'infinity'),
    ('constant_positive_unicode_infinity', 'parse_constant', '+∞', '∞'),
    ('constant_positive_imaginary', 'parse_constant', '+i', 'i'),
    ('constant_positive_pi', 'parse_constant', '+pi', 'pi'),
    ('constant_positive_nan', 'parse_constant', '+NAN', 'NaN'),
    ('constant_repeated_inf_sign', 'parse_constant', '++inf', 'invalid'),
    ('constant_combined_inf_sign', 'parse_constant', '+-inf', 'invalid'),
    ('constant_repeated_nan_sign', 'parse_constant', '++NAN', 'invalid'),
    ('constant_combined_nan_sign', 'parse_constant', '+-NAN', 'invalid'),
    ('constant_repeated_imaginary_sign', 'parse_constant', '++i', 'invalid'),
    ('constant_combined_pi_sign', 'parse_constant', '+-pi', 'invalid'),
    ('constant_empty_sign', 'parse_constant', '+', 'invalid')
ON CONFLICT(name) DO UPDATE SET input=excluded.input, expected=excluded.expected;

-- Real-cut phases match independently evaluated MPC reciprocal/atanh compositions, including signed zeros.
CREATE TABLE IF NOT EXISTS number_reciprocal_axis_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module, source, parent, table_name, operation) VALUES
    ('number.reciprocal_axis', 'tests/number/test_number_public_api.c', 'tests.run_number_public_api_tests',
     'number_reciprocal_axis_cases', NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source, parent=excluded.parent,
    table_name=excluded.table_name, operation=excluded.operation;
WITH precisions(digits) AS (VALUES(16),(32),(80),(300),(2000)),
sides(operation) AS (VALUES('real'),('upper'),('lower')),
sources(name, input, negative) AS (VALUES
    ('half', '0.5', 0),
    ('negative_half', '-0.5', 1),
    ('fraction', '1/3', 0),
    ('negative_fraction', '-1/3', 1),
    ('ordinary_decimal', '0.3141592653589793', 0),
    ('inside_axis_bound', '0.8749999999999999', 0),
    ('axis_bound', '0.875', 0),
    ('tiny', '1e-1000', 0),
    ('negative_tiny', '-1e-1000', 1),
    ('near_endpoint', '0.9999999999999999', 0),
    ('negative_near_endpoint', '-0.9999999999999999', 1))
INSERT INTO number_reciprocal_axis_cases(name, operation, input, expected, precision)
SELECT 'acoth_axis_' || name || '_' || operation || '_' || digits, operation, input,
       CASE WHEN negative AND operation <> 'lower' THEN '-1' ELSE '1' END, digits
FROM sources CROSS JOIN sides CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation, input=excluded.input,
    expected=excluded.expected, precision=excluded.precision;

-- Uniform random construction has its own table, separate from mathematical regression operations.
CREATE TABLE IF NOT EXISTS number_random_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 32 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))
) WITHOUT ROWID;

-- Exact random-bit fixtures generated independently with GMP integers and MPFR at the fixture precision.
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES ('number.random','tests/number/test_number_random.c','tests.run_number_random_tests','number_random_cases','random_bits') ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0001_0','random_bits','1 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0001_1','random_bits','1 1','0x8p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0001_2','random_bits','1 2','0x8p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0001_3','random_bits','1 3','0x8p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0001_4','random_bits','1 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0002_0','random_bits','2 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0002_1','random_bits','2 1','0xcp-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0002_2','random_bits','2 2','0x4p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0002_3','random_bits','2 3','0xcp-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0002_4','random_bits','2 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0053_0','random_bits','53 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0053_1','random_bits','53 1','0xf.ffffffffffff8p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0053_2','random_bits','53 2','0x8p-56');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0053_3','random_bits','53 3','0x8.0000000000008p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0053_4','random_bits','53 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0064_0','random_bits','64 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0064_1','random_bits','64 1','0xf.fffffffffffffffp-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0064_2','random_bits','64 2','0x1p-64');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0064_3','random_bits','64 3','0x8.000000000000001p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0064_4','random_bits','64 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0065_0','random_bits','65 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0065_1','random_bits','65 1','0xf.fffffffffffffff8p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0065_2','random_bits','65 2','0x8p-68');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0065_3','random_bits','65 3','0x8.0000000000000008p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0065_4','random_bits','65 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0106_0','random_bits','106 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0106_1','random_bits','106 1','0xf.fffffffffffffffffffffffffcp-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0106_2','random_bits','106 2','0x4p-108');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0106_3','random_bits','106 3','0x8.00000000000000000000000004p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0106_4','random_bits','106 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0127_0','random_bits','127 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0127_1','random_bits','127 1','0xf.ffffffffffffffffffffffffffffffep-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0127_2','random_bits','127 2','0x2p-128');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0127_3','random_bits','127 3','0x8.0000000000000000000000000000002p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0127_4','random_bits','127 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0128_0','random_bits','128 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0128_1','random_bits','128 1','0xf.fffffffffffffffffffffffffffffffp-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0128_2','random_bits','128 2','0x1p-128');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0128_3','random_bits','128 3','0x8.0000000000000000000000000000001p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0128_4','random_bits','128 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0129_0','random_bits','129 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0129_1','random_bits','129 1','0xf.fffffffffffffffffffffffffffffff8p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0129_2','random_bits','129 2','0x8p-132');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0129_3','random_bits','129 3','0x8.00000000000000000000000000000008p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0129_4','random_bits','129 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0256_0','random_bits','256 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0256_1','random_bits','256 1','0xf.fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffp-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0256_2','random_bits','256 2','0x1p-256');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0256_3','random_bits','256 3','0x8.000000000000000000000000000000000000000000000000000000000000001p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_0256_4','random_bits','256 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_1024_0','random_bits','1024 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_1024_1','random_bits','1024 1','0xf.fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffp-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_1024_2','random_bits','1024 2','0x1p-1024');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_1024_3','random_bits','1024 3','0x8.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_1024_4','random_bits','1024 4','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_4097_0','random_bits','4097 0','0x0p+0');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_4097_1','random_bits','4097 1','0xf.fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff8p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_4097_2','random_bits','4097 2','0x8p-4100');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_4097_3','random_bits','4097 3','0x8.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000008p-4');
INSERT OR IGNORE INTO number_random_cases(name,operation,input,expected) VALUES ('random_bits_4097_4','random_bits','4097 4','0x0p+0');

-- Intrinsic π multiples must survive native arithmetic and value lifetime operations.
CREATE TABLE IF NOT EXISTS number_angle_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 192 CHECK (precision BETWEEN 53 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.angles','tests/number/test_number_constants.c','tests.run_number_constant_tests.angles',
     'number_angle_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO number_angle_cases(name,operation,input,expected,precision)
WITH angles(label,op,ratio,want) AS (VALUES
    ('sin_pi','0','1/1','0'),
    ('sin_negative_pi','0','-1/1','0'),
    ('sin_five_pi','0','5/1','0'),
    ('sin_large_pi','0','999999999999999/1','0'),
    ('sin_half_pi','0','1/2','1'),
    ('sin_three_half_pi','0','3/2','-1'),
    ('sin_negative_half_pi','0','-1/2','-1'),
    ('sin_sixth_pi','0','1/6','1/2'),
    ('sin_five_sixth_pi','0','5/6','1/2'),
    ('sin_negative_sixth_pi','0','-1/6','-1/2'),
    ('cos_half_pi','1','1/2','0'),
    ('cos_negative_half_pi','1','-1/2','0'),
    ('cos_three_half_pi','1','3/2','0'),
    ('cos_pi','1','1/1','-1'),
    ('cos_four_pi','1','4/1','1'),
    ('cos_third_pi','1','1/3','1/2'),
    ('cos_two_third_pi','1','2/3','-1/2'),
    ('cos_negative_third_pi','1','-1/3','1/2'),
    ('tan_pi','2','1/1','0'),
    ('tan_quarter_pi','2','1/4','1'),
    ('tan_five_quarter_pi','2','5/4','1')),
precisions(bits) AS (VALUES(53),(106),(192),(323),(1024))
SELECT label||'_'||bits,op,ratio,want,bits FROM angles CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Binary and full decimal certification through the desktop ceiling. The precision column stays within
-- the shared catalogue's decimal range; operation carries the binary precision under test.
CREATE TABLE IF NOT EXISTS number_constant_precision_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 64 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.constant_precision','tests/number/test_number_constant_precision.c',
     'tests.run_number_constant_precision_tests.records','number_constant_precision_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;

-- Reference: base, scale before the half-integer power, twice the power, scale after it, log, negative.
INSERT INTO number_constant_precision_cases(name,operation,input,expected,precision)
WITH constants(label,recipe) AS (VALUES
    ('pi','0 1/1 2 1/1 0 0'),
    ('2pi','0 1/1 2 2/1 0 0'),
    ('pi/2','0 1/1 2 1/2 0 0'),
    ('-pi/2','0 1/1 2 1/2 0 1'),
    ('pi/4','0 1/1 2 1/4 0 0'),
    ('3pi/4','0 1/1 2 3/4 0 0'),
    ('pi/6','0 1/1 2 1/6 0 0'),
    ('pi/3','0 1/1 2 1/3 0 0'),
    ('2/pi','0 1/1 -2 2/1 0 0'),
    ('e','1 1/1 2 1/1 0 0'),
    ('1/e','2 1/1 2 1/1 0 0'),
    ('-1/e','2 1/1 2 1/1 0 1'),
    ('ln(2)','3 1/1 2 1/1 0 0'),
    ('ln(10)','4 1/1 2 1/1 0 0'),
    ('1/ln(2)','3 1/1 -2 1/1 0 0'),
    ('@gamma','5 1/1 2 1/1 0 0'),
    ('phi','6 1/1 2 1/1 0 0'),
    ('sqrt_half','7 1/1 2 1/2 0 0'),
    ('sqrt2','7 1/1 2 1/1 0 0'),
    ('sqrt3','8 1/1 2 1/1 0 0'),
    ('sqrt2/2','7 1/1 2 1/2 0 0'),
    ('sqrt3/2','8 1/1 2 1/2 0 0'),
    ('sqrt(2pi)','0 2/1 1 1/1 0 0'),
    ('sqrt(pi)','0 1/1 1 1/1 0 0'),
    ('sqrt(pi/2)','0 1/2 1 1/1 0 0'),
    ('1/sqrt(pi)','0 1/1 -1 1/1 0 0'),
    ('2/sqrt(pi)','0 1/1 -1 2/1 0 0'),
    ('-2/sqrt(pi)','0 1/1 -1 2/1 0 1'),
    ('1/sqrt(2pi)','0 2/1 -1 1/1 0 0'),
    ('log(sqrt(2pi))','0 2/1 1 1/1 1 0'),
    ('ln(2pi)','0 2/1 2 1/1 1 0'),
    ('pi^2','0 1/1 4 1/1 0 0'),
    ('(2pi)^3','0 2/1 6 1/1 0 0'),
    ('catalan','9 1/1 2 1/1 0 0'),
    ('apery','10 1/1 2 1/1 0 0')),
precisions(bits) AS (VALUES (53),(64),(97),(106),(256),(1024),(6656),(262144))
SELECT label||'_'||bits,bits,label,recipe,64 FROM constants CROSS JOIN precisions
WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;

-- Exact references generated independently with FLINT 3.4.0 partitions_fmpz_ui; no runtime dependency.
CREATE TABLE IF NOT EXISTS number_partition_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL DEFAULT 'partition', input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 80 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.partition','tests/number/test_number_exact.c','tests.run_number_exact_backend_tests.partition',
     'number_partition_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
WITH precisions(digits) AS (VALUES(17),(80),(300)), arguments(name,input,expected) AS (VALUES
    ('p0','0','1'),
    ('p1','1','1'),
    ('p50','50','204226'),
    ('p4095','4095','6791438981757527942853971220535536180531047708913790425981065509275'),
    ('p4096','4096','6927233917602120527467409170319882882996950147283323368445315320451'),
    ('p4097','4097','7065727209717020924213568946408088304801500785427149398792247630029'),
    ('p10000','10000','36167251325636293988820471890953695495016030339315650422081868605887952568754066420592310556052906916435144'),
    ('p100000','100000','27493510569775696512677516320986352688173429315980054758203125984302147328114964173055050741660736621590157844774296248940493063070200461792764493033510116079342457190155718943509725312466108452006369558934464248716828789832182345009262853831404597021307130674510624419227311238999702284408609370935531629697851569569892196108480158600569421098519'),
    ('p1000000','1000000','1471684986358223398631004760609895943484030484439142125334612747351666117418918618276330148873983597555842015374130600288095929387347128232270327849578001932784396072064228659048713020170971840761025676479860846908142829356706929785991290519899445490672219997823452874982974022288229850136767566294781887494687879003824699988197729200632068668735996662273816798266213482417208446631027428001918132198177180646511234542595026728424452592296781193448139994664730105742564359154794989181485285351370551399476719981691459022015599101959601417474075715430750022184895815209339012481734469448319323280150665384042994054179587751761294916248142479998802936507195257074485047571662771763903391442495113823298195263008336489826045837712202455304996382144601028531832004519046591968302787537418118486000612016852593542741980215046267245473237321845833427512524227465399130174076941280847400831542217999286071108336303316298289102444649696805395416791875480010852636774022023128467646919775022348562520747741843343657801534130704761975530375169707999287040285677841619347472368171772154046664303121315630003467104673818'),
    ('negative','-3','0'),
    ('fraction','3/2','nan'),
    ('inexact','3.5','nan'),
    ('too_wide','18446744073709551616','nan'))
INSERT INTO number_partition_cases(name,input,expected,precision)
SELECT name||'_'||digits,input,expected,digits FROM arguments CROSS JOIN precisions WHERE true
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected,precision=excluded.precision;

-- Generalised binomial references: exact falling polynomials and independent 4096-bit MPFR gamma references.
CREATE TABLE IF NOT EXISTS number_binomial_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 80 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.binomial','tests/number/test_number_exact.c','tests.run_number_exact_backend_tests.binomial',
     'number_binomial_cases',NULL)
ON CONFLICT(module) DO UPDATE SET table_name=excluded.table_name,operation=excluded.operation;
WITH arguments(name,input,expected) AS (VALUES
    ('half_two','1/2;2','-1/8'),
    ('half_three','1/2;3','1/16'),
    ('negative_half_three','-1/2;3','-5/16'),
    ('negative_integer_three','-4;3','-20'),
    ('zero_order','1/2;0','1'),
    ('zero_coefficient','2;3','0'),
    ('negative_order','1/2;-2','0'),
    ('wide_upper','18446744073709551616;2','170141183460469231722463931679029329920')),
backends(operation) AS (VALUES('exact'),('double'),('qfloat'),('qcomplex'))
INSERT INTO number_binomial_cases(name,operation,input,expected)
SELECT name||'_'||operation,operation,input,expected FROM arguments CROSS JOIN backends
WHERE name != 'wide_upper' OR operation='exact'
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected) VALUES
    ('complex_two','native','1+2i;2','-2+i'),
    ('complex_two_qcomplex','qcomplex','1+2i;2','-2+i'),
    ('complex_three','native','1+2i;3','-5/3i'),
    ('complex_three_qcomplex','qcomplex','1+2i;3','-5/3i')
ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('pi3_native','native','pi;3','1.28010813070188846598302147233865792744642152381882457614239652662698221046341805096957507868857727225372339887947196723934537708422511616903004332278779291766050606072363546502860494959677063109347242820223917914802662343742462909311780805935593583288604778681218295660306460255641897819730690150322516608483551283621412268887880681187608048514873127088212597',80) ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('pi3_double','double','pi;3','1.28010813070188846598302147233865792744642152381882457614239652662698221046341805096957507868857727225372339887947196723934537708422511616903004332278779291766050606072363546502860494959677063109347242820223917914802662343742462909311780805935593583288604778681218295660306460255641897819730690150322516608483551283621412268887880681187608048514873127088212597',80) ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('pi3_qfloat','qfloat','pi;3','1.28010813070188846598302147233865792744642152381882457614239652662698221046341805096957507868857727225372339887947196723934537708422511616903004332278779291766050606072363546502860494959677063109347242820223917914802662343742462909311780805935593583288604778681218295660306460255641897819730690150322516608483551283621412268887880681187608048514873127088212597',80) ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('pi3_qcomplex','qcomplex','pi;3','1.28010813070188846598302147233865792744642152381882457614239652662698221046341805096957507868857727225372339887947196723934537708422511616903004332278779291766050606072363546502860494959677063109347242820223917914802662343742462909311780805935593583288604778681218295660306460255641897819730690150322516608483551283621412268887880681187608048514873127088212597',80) ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('pi3_native_300','native','pi;3','1.28010813070188846598302147233865792744642152381882457614239652662698221046341805096957507868857727225372339887947196723934537708422511616903004332278779291766050606072363546502860494959677063109347242820223917914802662343742462909311780805935593583288604778681218295660306460255641897819730690150322516608483551283621412268887880681187608048514873127088212597',300) ON CONFLICT(name) DO UPDATE SET expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('half225_native','native','1/2;9/4','-0.0719136801584505808890580963140736977021158620590720173786595509151843984648687577087456182970045028630086675591291689994942488244803583397639274289141047901861379909694468131770016237765378020044898689696668927605814690020170201699325647347515018778826717720452752872170816547913489884653288684227935132470233705206989596451387499970667137849870807144432913519',80) ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('half225_double','double','1/2;9/4','-0.0719136801584505808890580963140736977021158620590720173786595509151843984648687577087456182970045028630086675591291689994942488244803583397639274289141047901861379909694468131770016237765378020044898689696668927605814690020170201699325647347515018778826717720452752872170816547913489884653288684227935132470233705206989596451387499970667137849870807144432913519',80) ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('half225_qfloat','qfloat','1/2;9/4','-0.0719136801584505808890580963140736977021158620590720173786595509151843984648687577087456182970045028630086675591291689994942488244803583397639274289141047901861379909694468131770016237765378020044898689696668927605814690020170201699325647347515018778826717720452752872170816547913489884653288684227935132470233705206989596451387499970667137849870807144432913519',80) ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
INSERT INTO number_binomial_cases(name,operation,input,expected,precision) VALUES ('half225_qcomplex','qcomplex','1/2;9/4','-0.0719136801584505808890580963140736977021158620590720173786595509151843984648687577087456182970045028630086675591291689994942488244803583397639274289141047901861379909694468131770016237765378020044898689696668927605814690020170201699325647347515018778826717720452752872170816547913489884653288684227935132470233705206989596451387499970667137849870807144432913519',80) ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected;
-- Original non-integral binomial indices checked at independent 768/1536-bit oracle budgets.
CREATE TABLE IF NOT EXISTS fraction_binomial_continuation_case (id INTEGER PRIMARY KEY,upper_text TEXT NOT NULL,lower_text TEXT NOT NULL,precision INTEGER NOT NULL,expected TEXT NOT NULL);
INSERT INTO fraction_binomial_continuation_case VALUES(0,'1/2','1/2',256,'1.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00') ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,precision=excluded.precision,expected=excluded.expected;
INSERT INTO fraction_binomial_continuation_case VALUES(1,'-1/2','1/2',256,'0.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e+00') ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,precision=excluded.precision,expected=excluded.expected;
INSERT INTO fraction_binomial_continuation_case VALUES(2,'5/3','1/2',256,'1.568576284463679002319149214557684661184451092779185617329590849331820993940196278465542139e+00') ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,precision=excluded.precision,expected=excluded.expected;
INSERT INTO fraction_binomial_continuation_case VALUES(3,'-17/6','1/2',256,'-3.148476846059635805242160236990117303705660836491046782774976162224801474108897617075153830e+00') ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,precision=excluded.precision,expected=excluded.expected;
INSERT INTO fraction_binomial_continuation_case VALUES(4,'6/3','1/2',256,'1.697652726313550248201426809306819861700902887898202119975118336628232508098411413687700932e+00') ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,precision=excluded.precision,expected=excluded.expected;
INSERT INTO fraction_binomial_continuation_case VALUES(5,'-12/3','1/2',256,'undefined') ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,precision=excluded.precision,expected=excluded.expected;
INSERT INTO fraction_binomial_continuation_case VALUES(6,'123456789012345678901234567890123456789/17','1/2',256,'3.040801614866247608287292750440516746989027754877435655085116447548391347760159188146199158e+18') ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,precision=excluded.precision,expected=excluded.expected;
INSERT INTO fraction_binomial_continuation_case VALUES(7,'1','25/36',256,'1.228816274197685701073801501968172534513048102248171114719224357469899992362515586935771108e+00') ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,precision=excluded.precision,expected=excluded.expected;
-- Finite exponential saturation is independent of selected significand precision. Base-two
-- endpoints remain representable: exp2(-2^63) and exp2(2^62) must never become zero or infinity.
CREATE TABLE IF NOT EXISTS exponential_range_limits (
    id INTEGER PRIMARY KEY,
    operation INTEGER NOT NULL,
    source_scale INTEGER NOT NULL,
    negative INTEGER NOT NULL,
    result_kind INTEGER NOT NULL,
    result_scale INTEGER NOT NULL DEFAULT 0,
    source_word INTEGER NOT NULL DEFAULT 1
);
INSERT INTO exponential_range_limits(id,operation,source_scale,negative,result_kind,result_scale) VALUES
    (1,0,63,0,1,0),
    (2,0,63,1,0,0),
    (3,0,333,0,1,0),
    (4,0,333,1,0,0),
    (5,1,63,0,1,0),
    (6,1,63,1,2,0),
    (7,1,333,0,1,0),
    (8,1,333,1,2,0),
    (9,2,64,0,1,0),
    (10,2,64,1,0,0),
    (11,2,333,0,1,0),
    (12,2,333,1,0,0),
    (13,3,63,0,1,0),
    (14,3,63,1,0,0),
    (15,3,333,0,1,0),
    (16,3,333,1,0,0),
    (17,2,63,1,3,-9223372036854775808),
    (18,2,62,0,3,4611686018427387904),
    (19,0,62,0,4,0),
    (20,0,62,1,4,0)
ON CONFLICT(id) DO UPDATE SET operation=excluded.operation,source_scale=excluded.source_scale,
    negative=excluded.negative,result_kind=excluded.result_kind,result_scale=excluded.result_scale;
INSERT INTO exponential_range_limits(id,operation,source_scale,negative,result_kind,source_word) VALUES
    (21,0,60,0,1,7),
    (22,0,60,1,0,7),
    (23,1,60,0,1,7),
    (24,1,60,1,2,7)
ON CONFLICT(id) DO UPDATE SET operation=excluded.operation,source_scale=excluded.source_scale,
    negative=excluded.negative,result_kind=excluded.result_kind,source_word=excluded.source_word;

-- Independently generated by bench/number/native/number/generate_power_arithmetic.c.
CREATE TABLE IF NOT EXISTS number_power_arithmetic_cases (
    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,
    precision INTEGER NOT NULL DEFAULT 32 CHECK (precision BETWEEN 1 AND 10000),
    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))
) WITHOUT ROWID;
INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES
    ('number.power_arithmetic','tests/number/test_number_public_api.c','tests.run_number_public_api_tests',
     'number_power_arithmetic_cases',NULL)
ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,
    table_name=excluded.table_name,operation=excluded.operation;
INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES
    ('rational_square_00','rational_square','0/11','0',32),
    ('rational_square_01','rational_square','17/1','289',32),
    ('rational_square_02','rational_square','1/2','1/4',32),
    ('rational_square_03','rational_square','-6/9','4/9',32),
    ('rational_square_04','rational_square','7/13','49/169',32),
    ('rational_square_05','rational_square','-7/13','49/169',32),
    ('rational_square_06','rational_square','18446744073709551615/18446744073709551614','340282366920938463426481119284349108225/340282366920938463389587631136930004996',32),
    ('rational_square_07','rational_square','340282366920938463463374607431768211457/18446744073709551616','115792089237316195423570985008687907853950549399482440966384333222776666062849/340282366920938463463374607431768211456',32),
    ('rational_square_08','rational_square','-340282366920938463463374607431768211457/18446744073709551616','115792089237316195423570985008687907853950549399482440966384333222776666062849/340282366920938463463374607431768211456',32),
    ('rational_square_09','rational_square','97128534091520311412078115857277804694847051212062325796074342369690095336188259720191897149915705664060543/68647976601306097149819007990813932172694353001433054093944634591855431833976560521225596406614545549772963','9433952134767623365733201974362848610410189043524467406034590251210804568078895951255924301636711491829833470402162295863610163606652201665771907699100587506624187803387343151837570590807176793376374032034769454849/4712544691453469413157909799341980997695509571678520142028605519501267456635724447946073107920520112272051097652458426099837521626606611394594295866707526688769820670744173581068785729069261370287709343980845799369',32),
    ('integer_power_2_0_0','integer_power','2 -3 1.23456789','1',32),
    ('integer_power_2_0_1','integer_power','2 0 1.23456789','1',32),
    ('integer_power_2_0_2','integer_power','2 1 1.23456789','1',32),
    ('integer_power_2_0_3','integer_power','2 2 1.23456789','1',32),
    ('integer_power_2_0_4','integer_power','2 3 1.23456789','1',32),
    ('integer_power_2_0_5','integer_power','2 4 1.23456789','1',32),
    ('integer_power_2_0_6','integer_power','2 7 1.23456789','1',32),
    ('integer_power_2_0_7','integer_power','2 16 1.23456789','1',32),
    ('integer_power_2_0_8','integer_power','2 31 1.23456789','1',32),
    ('integer_power_2_0_9','integer_power','2 64 1.23456789','1',32),
    ('integer_power_2_0_10','integer_power','2 65 1.23456789','1',32),
    ('integer_power_2_1_0','integer_power','2 -3 -1.23456789','-1',32),
    ('integer_power_2_1_1','integer_power','2 0 -1.23456789','1',32),
    ('integer_power_2_1_2','integer_power','2 1 -1.23456789','-1',32),
    ('integer_power_2_1_3','integer_power','2 2 -1.23456789','1',32),
    ('integer_power_2_1_4','integer_power','2 3 -1.23456789','-1',32),
    ('integer_power_2_1_5','integer_power','2 4 -1.23456789','1',32),
    ('integer_power_2_1_6','integer_power','2 7 -1.23456789','-1',32),
    ('integer_power_2_1_7','integer_power','2 16 -1.23456789','1',32),
    ('integer_power_2_1_8','integer_power','2 31 -1.23456789','-1',32),
    ('integer_power_2_1_9','integer_power','2 64 -1.23456789','1',32),
    ('integer_power_2_1_10','integer_power','2 65 -1.23456789','-1',32),
    ('integer_power_2_2_0','integer_power','2 -3 1.5','1/4',32),
    ('integer_power_2_2_1','integer_power','2 0 1.5','1',32),
    ('integer_power_2_2_2','integer_power','2 1 1.5','3/2',32),
    ('integer_power_2_2_3','integer_power','2 2 1.5','2',32),
    ('integer_power_2_2_4','integer_power','2 3 1.5','3',32),
    ('integer_power_2_2_5','integer_power','2 4 1.5','6',32),
    ('integer_power_2_2_6','integer_power','2 7 1.5','16',32),
    ('integer_power_2_2_7','integer_power','2 16 1.5','768',32),
    ('integer_power_2_2_8','integer_power','2 31 1.5','262144',32),
    ('integer_power_2_2_9','integer_power','2 64 1.5','206158430208',32),
    ('integer_power_2_2_10','integer_power','2 65 1.5','274877906944',32),
    ('integer_power_2_3_0','integer_power','2 -3 -0.5','-8',32),
    ('integer_power_2_3_1','integer_power','2 0 -0.5','1',32),
    ('integer_power_2_3_2','integer_power','2 1 -0.5','-1/2',32),
    ('integer_power_2_3_3','integer_power','2 2 -0.5','1/4',32),
    ('integer_power_2_3_4','integer_power','2 3 -0.5','-1/8',32),
    ('integer_power_2_3_5','integer_power','2 4 -0.5','1/16',32),
    ('integer_power_2_3_6','integer_power','2 7 -0.5','-1/128',32),
    ('integer_power_2_3_7','integer_power','2 16 -0.5','1/65536',32),
    ('integer_power_2_3_8','integer_power','2 31 -0.5','-1/2147483648',32),
    ('integer_power_2_3_9','integer_power','2 64 -0.5','1/18446744073709551616',32),
    ('integer_power_2_3_10','integer_power','2 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_2_4_0','integer_power','2 -3 0.0','inf',32),
    ('integer_power_2_4_1','integer_power','2 0 0.0','1',32),
    ('integer_power_2_4_2','integer_power','2 1 0.0','0.0',32),
    ('integer_power_2_4_3','integer_power','2 2 0.0','0.0',32),
    ('integer_power_2_4_4','integer_power','2 3 0.0','0.0',32),
    ('integer_power_2_4_5','integer_power','2 4 0.0','0.0',32),
    ('integer_power_2_4_6','integer_power','2 7 0.0','0.0',32),
    ('integer_power_2_4_7','integer_power','2 16 0.0','0.0',32),
    ('integer_power_2_4_8','integer_power','2 31 0.0','0.0',32),
    ('integer_power_2_4_9','integer_power','2 64 0.0','0.0',32),
    ('integer_power_2_4_10','integer_power','2 65 0.0','0.0',32),
    ('integer_power_2_5_0','integer_power','2 -3 -0.0','-inf',32),
    ('integer_power_2_5_1','integer_power','2 0 -0.0','1',32),
    ('integer_power_2_5_2','integer_power','2 1 -0.0','-0.0',32),
    ('integer_power_2_5_3','integer_power','2 2 -0.0','0.0',32),
    ('integer_power_2_5_4','integer_power','2 3 -0.0','-0.0',32),
    ('integer_power_2_5_5','integer_power','2 4 -0.0','0.0',32),
    ('integer_power_2_5_6','integer_power','2 7 -0.0','-0.0',32),
    ('integer_power_2_5_7','integer_power','2 16 -0.0','0.0',32),
    ('integer_power_2_5_8','integer_power','2 31 -0.0','-0.0',32),
    ('integer_power_2_5_9','integer_power','2 64 -0.0','0.0',32),
    ('integer_power_2_5_10','integer_power','2 65 -0.0','-0.0',32),
    ('integer_power_3_0_0','integer_power','3 -3 1.23456789','1/2',32),
    ('integer_power_3_0_1','integer_power','3 0 1.23456789','1',32),
    ('integer_power_3_0_2','integer_power','3 1 1.23456789','5/4',32),
    ('integer_power_3_0_3','integer_power','3 2 1.23456789','3/2',32),
    ('integer_power_3_0_4','integer_power','3 3 1.23456789','2',32),
    ('integer_power_3_0_5','integer_power','3 4 1.23456789','5/2',32),
    ('integer_power_3_0_6','integer_power','3 7 1.23456789','5',32),
    ('integer_power_3_0_7','integer_power','3 16 1.23456789','32',32),
    ('integer_power_3_0_8','integer_power','3 31 1.23456789','1024',32),
    ('integer_power_3_0_9','integer_power','3 64 1.23456789','1572864',32),
    ('integer_power_3_0_10','integer_power','3 65 1.23456789','2097152',32),
    ('integer_power_3_1_0','integer_power','3 -3 -1.23456789','-1/2',32),
    ('integer_power_3_1_1','integer_power','3 0 -1.23456789','1',32),
    ('integer_power_3_1_2','integer_power','3 1 -1.23456789','-5/4',32),
    ('integer_power_3_1_3','integer_power','3 2 -1.23456789','3/2',32),
    ('integer_power_3_1_4','integer_power','3 3 -1.23456789','-2',32),
    ('integer_power_3_1_5','integer_power','3 4 -1.23456789','5/2',32),
    ('integer_power_3_1_6','integer_power','3 7 -1.23456789','-5',32),
    ('integer_power_3_1_7','integer_power','3 16 -1.23456789','32',32),
    ('integer_power_3_1_8','integer_power','3 31 -1.23456789','-1024',32),
    ('integer_power_3_1_9','integer_power','3 64 -1.23456789','1572864',32),
    ('integer_power_3_1_10','integer_power','3 65 -1.23456789','-2097152',32),
    ('integer_power_3_2_0','integer_power','3 -3 1.5','5/16',32),
    ('integer_power_3_2_1','integer_power','3 0 1.5','1',32),
    ('integer_power_3_2_2','integer_power','3 1 1.5','3/2',32),
    ('integer_power_3_2_3','integer_power','3 2 1.5','2',32),
    ('integer_power_3_2_4','integer_power','3 3 1.5','7/2',32),
    ('integer_power_3_2_5','integer_power','3 4 1.5','5',32),
    ('integer_power_3_2_6','integer_power','3 7 1.5','16',32),
    ('integer_power_3_2_7','integer_power','3 16 1.5','640',32),
    ('integer_power_3_2_8','integer_power','3 31 1.5','262144',32),
    ('integer_power_3_2_9','integer_power','3 64 1.5','171798691840',32),
    ('integer_power_3_2_10','integer_power','3 65 1.5','274877906944',32),
    ('integer_power_3_3_0','integer_power','3 -3 -0.5','-8',32),
    ('integer_power_3_3_1','integer_power','3 0 -0.5','1',32),
    ('integer_power_3_3_2','integer_power','3 1 -0.5','-1/2',32),
    ('integer_power_3_3_3','integer_power','3 2 -0.5','1/4',32),
    ('integer_power_3_3_4','integer_power','3 3 -0.5','-1/8',32),
    ('integer_power_3_3_5','integer_power','3 4 -0.5','1/16',32),
    ('integer_power_3_3_6','integer_power','3 7 -0.5','-1/128',32),
    ('integer_power_3_3_7','integer_power','3 16 -0.5','1/65536',32),
    ('integer_power_3_3_8','integer_power','3 31 -0.5','-1/2147483648',32),
    ('integer_power_3_3_9','integer_power','3 64 -0.5','1/18446744073709551616',32),
    ('integer_power_3_3_10','integer_power','3 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_3_4_0','integer_power','3 -3 0.0','inf',32),
    ('integer_power_3_4_1','integer_power','3 0 0.0','1',32),
    ('integer_power_3_4_2','integer_power','3 1 0.0','0.0',32),
    ('integer_power_3_4_3','integer_power','3 2 0.0','0.0',32),
    ('integer_power_3_4_4','integer_power','3 3 0.0','0.0',32),
    ('integer_power_3_4_5','integer_power','3 4 0.0','0.0',32),
    ('integer_power_3_4_6','integer_power','3 7 0.0','0.0',32),
    ('integer_power_3_4_7','integer_power','3 16 0.0','0.0',32),
    ('integer_power_3_4_8','integer_power','3 31 0.0','0.0',32),
    ('integer_power_3_4_9','integer_power','3 64 0.0','0.0',32),
    ('integer_power_3_4_10','integer_power','3 65 0.0','0.0',32),
    ('integer_power_3_5_0','integer_power','3 -3 -0.0','-inf',32),
    ('integer_power_3_5_1','integer_power','3 0 -0.0','1',32),
    ('integer_power_3_5_2','integer_power','3 1 -0.0','-0.0',32),
    ('integer_power_3_5_3','integer_power','3 2 -0.0','0.0',32),
    ('integer_power_3_5_4','integer_power','3 3 -0.0','-0.0',32),
    ('integer_power_3_5_5','integer_power','3 4 -0.0','0.0',32),
    ('integer_power_3_5_6','integer_power','3 7 -0.0','-0.0',32),
    ('integer_power_3_5_7','integer_power','3 16 -0.0','0.0',32),
    ('integer_power_3_5_8','integer_power','3 31 -0.0','-0.0',32),
    ('integer_power_3_5_9','integer_power','3 64 -0.0','0.0',32),
    ('integer_power_3_5_10','integer_power','3 65 -0.0','-0.0',32),
    ('integer_power_16_0_0','integer_power','16 -3 1.23456789','34829/65536',32),
    ('integer_power_16_0_1','integer_power','16 0 1.23456789','1',32),
    ('integer_power_16_0_2','integer_power','16 1 1.23456789','20227/16384',32),
    ('integer_power_16_0_3','integer_power','16 2 1.23456789','49943/32768',32),
    ('integer_power_16_0_4','integer_power','16 3 1.23456789','61657/32768',32),
    ('integer_power_16_0_5','integer_power','16 4 1.23456789','9515/4096',32),
    ('integer_power_16_0_6','integer_power','16 7 1.23456789','35807/8192',32),
    ('integer_power_16_0_7','integer_power','16 16 1.23456789','59637/2048',32),
    ('integer_power_16_0_8','integer_power','16 31 1.23456789','21979/32',32),
    ('integer_power_16_0_9','integer_power','16 64 1.23456789','719008',32),
    ('integer_power_16_0_10','integer_power','16 65 1.23456789','887664',32),
    ('integer_power_16_1_0','integer_power','16 -3 -1.23456789','-34829/65536',32),
    ('integer_power_16_1_1','integer_power','16 0 -1.23456789','1',32),
    ('integer_power_16_1_2','integer_power','16 1 -1.23456789','-20227/16384',32),
    ('integer_power_16_1_3','integer_power','16 2 -1.23456789','49943/32768',32),
    ('integer_power_16_1_4','integer_power','16 3 -1.23456789','-61657/32768',32),
    ('integer_power_16_1_5','integer_power','16 4 -1.23456789','9515/4096',32),
    ('integer_power_16_1_6','integer_power','16 7 -1.23456789','-35807/8192',32),
    ('integer_power_16_1_7','integer_power','16 16 -1.23456789','59637/2048',32),
    ('integer_power_16_1_8','integer_power','16 31 -1.23456789','-21979/32',32),
    ('integer_power_16_1_9','integer_power','16 64 -1.23456789','719008',32),
    ('integer_power_16_1_10','integer_power','16 65 -1.23456789','-887664',32),
    ('integer_power_16_2_0','integer_power','16 -3 1.5','9709/32768',32),
    ('integer_power_16_2_1','integer_power','16 0 1.5','1',32),
    ('integer_power_16_2_2','integer_power','16 1 1.5','3/2',32),
    ('integer_power_16_2_3','integer_power','16 2 1.5','9/4',32),
    ('integer_power_16_2_4','integer_power','16 3 1.5','27/8',32),
    ('integer_power_16_2_5','integer_power','16 4 1.5','81/16',32),
    ('integer_power_16_2_6','integer_power','16 7 1.5','2187/128',32),
    ('integer_power_16_2_7','integer_power','16 16 1.5','21019/32',32),
    ('integer_power_16_2_8','integer_power','16 31 1.5','287624',32),
    ('integer_power_16_2_9','integer_power','16 64 1.5','186139017216',32),
    ('integer_power_16_2_10','integer_power','16 65 1.5','279206428672',32),
    ('integer_power_16_3_0','integer_power','16 -3 -0.5','-8',32),
    ('integer_power_16_3_1','integer_power','16 0 -0.5','1',32),
    ('integer_power_16_3_2','integer_power','16 1 -0.5','-1/2',32),
    ('integer_power_16_3_3','integer_power','16 2 -0.5','1/4',32),
    ('integer_power_16_3_4','integer_power','16 3 -0.5','-1/8',32),
    ('integer_power_16_3_5','integer_power','16 4 -0.5','1/16',32),
    ('integer_power_16_3_6','integer_power','16 7 -0.5','-1/128',32),
    ('integer_power_16_3_7','integer_power','16 16 -0.5','1/65536',32),
    ('integer_power_16_3_8','integer_power','16 31 -0.5','-1/2147483648',32),
    ('integer_power_16_3_9','integer_power','16 64 -0.5','1/18446744073709551616',32),
    ('integer_power_16_3_10','integer_power','16 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_16_4_0','integer_power','16 -3 0.0','inf',32),
    ('integer_power_16_4_1','integer_power','16 0 0.0','1',32),
    ('integer_power_16_4_2','integer_power','16 1 0.0','0.0',32),
    ('integer_power_16_4_3','integer_power','16 2 0.0','0.0',32),
    ('integer_power_16_4_4','integer_power','16 3 0.0','0.0',32),
    ('integer_power_16_4_5','integer_power','16 4 0.0','0.0',32),
    ('integer_power_16_4_6','integer_power','16 7 0.0','0.0',32),
    ('integer_power_16_4_7','integer_power','16 16 0.0','0.0',32),
    ('integer_power_16_4_8','integer_power','16 31 0.0','0.0',32),
    ('integer_power_16_4_9','integer_power','16 64 0.0','0.0',32),
    ('integer_power_16_4_10','integer_power','16 65 0.0','0.0',32),
    ('integer_power_16_5_0','integer_power','16 -3 -0.0','-inf',32),
    ('integer_power_16_5_1','integer_power','16 0 -0.0','1',32),
    ('integer_power_16_5_2','integer_power','16 1 -0.0','-0.0',32),
    ('integer_power_16_5_3','integer_power','16 2 -0.0','0.0',32),
    ('integer_power_16_5_4','integer_power','16 3 -0.0','-0.0',32),
    ('integer_power_16_5_5','integer_power','16 4 -0.0','0.0',32),
    ('integer_power_16_5_6','integer_power','16 7 -0.0','-0.0',32),
    ('integer_power_16_5_7','integer_power','16 16 -0.0','0.0',32),
    ('integer_power_16_5_8','integer_power','16 31 -0.0','-0.0',32),
    ('integer_power_16_5_9','integer_power','16 64 -0.0','0.0',32),
    ('integer_power_16_5_10','integer_power','16 65 -0.0','-0.0',32),
    ('integer_power_53_0_0','integer_power','53 -3 1.23456789','2393397554909157/4503599627370496',32),
    ('integer_power_53_0_1','integer_power','53 0 1.23456789','1',32),
    ('integer_power_53_0_2','integer_power','53 1 1.23456789','5559999489367579/4503599627370496',32),
    ('integer_power_53_0_3','integer_power','53 2 1.23456789','6864196837989609/4503599627370496',32),
    ('integer_power_53_0_4','integer_power','53 3 1.23456789','4237158503410751/2251799813685248',32),
    ('integer_power_53_0_5','integer_power','53 4 1.23456789','653882479143921/281474976710656',32),
    ('integer_power_53_0_6','integer_power','53 7 1.23456789','4921580843728123/1125899906842624',32),
    ('integer_power_53_0_7','integer_power','53 16 1.23456789','8197462272572411/281474976710656',32),
    ('integer_power_53_0_8','integer_power','53 31 1.23456789','1510755258133385/2199023255552',32),
    ('integer_power_53_0_9','integer_power','53 64 1.23456789','3089714849107911/4294967296',32),
    ('integer_power_53_0_10','integer_power','53 65 1.23456789','7628925483929643/8589934592',32),
    ('integer_power_53_1_0','integer_power','53 -3 -1.23456789','-2393397554909157/4503599627370496',32),
    ('integer_power_53_1_1','integer_power','53 0 -1.23456789','1',32),
    ('integer_power_53_1_2','integer_power','53 1 -1.23456789','-5559999489367579/4503599627370496',32),
    ('integer_power_53_1_3','integer_power','53 2 -1.23456789','6864196837989609/4503599627370496',32),
    ('integer_power_53_1_4','integer_power','53 3 -1.23456789','-4237158503410751/2251799813685248',32),
    ('integer_power_53_1_5','integer_power','53 4 -1.23456789','653882479143921/281474976710656',32),
    ('integer_power_53_1_6','integer_power','53 7 -1.23456789','-4921580843728123/1125899906842624',32),
    ('integer_power_53_1_7','integer_power','53 16 -1.23456789','8197462272572411/281474976710656',32),
    ('integer_power_53_1_8','integer_power','53 31 -1.23456789','-1510755258133385/2199023255552',32),
    ('integer_power_53_1_9','integer_power','53 64 -1.23456789','3089714849107911/4294967296',32),
    ('integer_power_53_1_10','integer_power','53 65 -1.23456789','-7628925483929643/8589934592',32),
    ('integer_power_53_2_0','integer_power','53 -3 1.5','667199944795629/2251799813685248',32),
    ('integer_power_53_2_1','integer_power','53 0 1.5','1',32),
    ('integer_power_53_2_2','integer_power','53 1 1.5','3/2',32),
    ('integer_power_53_2_3','integer_power','53 2 1.5','9/4',32),
    ('integer_power_53_2_4','integer_power','53 3 1.5','27/8',32),
    ('integer_power_53_2_5','integer_power','53 4 1.5','81/16',32),
    ('integer_power_53_2_6','integer_power','53 7 1.5','2187/128',32),
    ('integer_power_53_2_7','integer_power','53 16 1.5','43046721/65536',32),
    ('integer_power_53_2_8','integer_power','53 31 1.5','617673396283947/2147483648',32),
    ('integer_power_53_2_9','integer_power','53 64 1.5','6099447738514585/32768',32),
    ('integer_power_53_2_10','integer_power','53 65 1.5','4574585803885939/16384',32),
    ('integer_power_53_3_0','integer_power','53 -3 -0.5','-8',32),
    ('integer_power_53_3_1','integer_power','53 0 -0.5','1',32),
    ('integer_power_53_3_2','integer_power','53 1 -0.5','-1/2',32),
    ('integer_power_53_3_3','integer_power','53 2 -0.5','1/4',32),
    ('integer_power_53_3_4','integer_power','53 3 -0.5','-1/8',32),
    ('integer_power_53_3_5','integer_power','53 4 -0.5','1/16',32),
    ('integer_power_53_3_6','integer_power','53 7 -0.5','-1/128',32),
    ('integer_power_53_3_7','integer_power','53 16 -0.5','1/65536',32),
    ('integer_power_53_3_8','integer_power','53 31 -0.5','-1/2147483648',32),
    ('integer_power_53_3_9','integer_power','53 64 -0.5','1/18446744073709551616',32),
    ('integer_power_53_3_10','integer_power','53 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_53_4_0','integer_power','53 -3 0.0','inf',32),
    ('integer_power_53_4_1','integer_power','53 0 0.0','1',32),
    ('integer_power_53_4_2','integer_power','53 1 0.0','0.0',32),
    ('integer_power_53_4_3','integer_power','53 2 0.0','0.0',32),
    ('integer_power_53_4_4','integer_power','53 3 0.0','0.0',32),
    ('integer_power_53_4_5','integer_power','53 4 0.0','0.0',32),
    ('integer_power_53_4_6','integer_power','53 7 0.0','0.0',32),
    ('integer_power_53_4_7','integer_power','53 16 0.0','0.0',32),
    ('integer_power_53_4_8','integer_power','53 31 0.0','0.0',32),
    ('integer_power_53_4_9','integer_power','53 64 0.0','0.0',32),
    ('integer_power_53_4_10','integer_power','53 65 0.0','0.0',32),
    ('integer_power_53_5_0','integer_power','53 -3 -0.0','-inf',32),
    ('integer_power_53_5_1','integer_power','53 0 -0.0','1',32),
    ('integer_power_53_5_2','integer_power','53 1 -0.0','-0.0',32),
    ('integer_power_53_5_3','integer_power','53 2 -0.0','0.0',32),
    ('integer_power_53_5_4','integer_power','53 3 -0.0','-0.0',32),
    ('integer_power_53_5_5','integer_power','53 4 -0.0','0.0',32),
    ('integer_power_53_5_6','integer_power','53 7 -0.0','-0.0',32),
    ('integer_power_53_5_7','integer_power','53 16 -0.0','0.0',32),
    ('integer_power_53_5_8','integer_power','53 31 -0.0','-0.0',32),
    ('integer_power_53_5_9','integer_power','53 64 -0.0','0.0',32),
    ('integer_power_53_5_10','integer_power','53 65 -0.0','-0.0',32),
    ('integer_power_64_0_0','integer_power','64 -3 1.23456789','2450839096226976173/4611686018427387904',32),
    ('integer_power_64_0_1','integer_power','64 0 1.23456789','1',32),
    ('integer_power_64_0_2','integer_power','64 1 1.23456789','5693439477112401403/4611686018427387904',32),
    ('integer_power_64_0_3','integer_power','64 2 1.23456789','7028937562101360693/4611686018427387904',32),
    ('integer_power_64_0_4','integer_power','64 3 1.23456789','17355401229970441675/9223372036854775808',32),
    ('integer_power_64_0_5','integer_power','64 4 1.23456789','10713210538294006471/4611686018427387904',32),
    ('integer_power_64_0_6','integer_power','64 7 1.23456789','314981173998600075/72057594037927936',32),
    ('integer_power_64_0_7','integer_power','64 16 1.23456789','2098550341778540297/72057594037927936',32),
    ('integer_power_64_0_8','integer_power','64 31 1.23456789','6188053537314361873/9007199254740992',32),
    ('integer_power_64_0_9','integer_power','64 64 1.23456789','12655472021946074581/17592186044416',32),
    ('integer_power_64_0_10','integer_power','64 65 1.23456789','7812019695543999495/8796093022208',32),
    ('integer_power_64_1_0','integer_power','64 -3 -1.23456789','-2450839096226976173/4611686018427387904',32),
    ('integer_power_64_1_1','integer_power','64 0 -1.23456789','1',32),
    ('integer_power_64_1_2','integer_power','64 1 -1.23456789','-5693439477112401403/4611686018427387904',32),
    ('integer_power_64_1_3','integer_power','64 2 -1.23456789','7028937562101360693/4611686018427387904',32),
    ('integer_power_64_1_4','integer_power','64 3 -1.23456789','-17355401229970441675/9223372036854775808',32),
    ('integer_power_64_1_5','integer_power','64 4 -1.23456789','10713210538294006471/4611686018427387904',32),
    ('integer_power_64_1_6','integer_power','64 7 -1.23456789','-314981173998600075/72057594037927936',32),
    ('integer_power_64_1_7','integer_power','64 16 -1.23456789','2098550341778540297/72057594037927936',32),
    ('integer_power_64_1_8','integer_power','64 31 -1.23456789','-6188053537314361873/9007199254740992',32),
    ('integer_power_64_1_9','integer_power','64 64 -1.23456789','12655472021946074581/17592186044416',32),
    ('integer_power_64_1_10','integer_power','64 65 -1.23456789','-7812019695543999495/8796093022208',32),
    ('integer_power_64_2_0','integer_power','64 -3 1.5','10931403895531586143/36893488147419103232',32),
    ('integer_power_64_2_1','integer_power','64 0 1.5','1',32),
    ('integer_power_64_2_2','integer_power','64 1 1.5','3/2',32),
    ('integer_power_64_2_3','integer_power','64 2 1.5','9/4',32),
    ('integer_power_64_2_4','integer_power','64 3 1.5','27/8',32),
    ('integer_power_64_2_5','integer_power','64 4 1.5','81/16',32),
    ('integer_power_64_2_6','integer_power','64 7 1.5','2187/128',32),
    ('integer_power_64_2_7','integer_power','64 16 1.5','43046721/65536',32),
    ('integer_power_64_2_8','integer_power','64 31 1.5','617673396283947/2147483648',32),
    ('integer_power_64_2_9','integer_power','64 64 1.5','6245834484238935119/33554432',32),
    ('integer_power_64_2_10','integer_power','64 65 1.5','9368751726358402679/33554432',32),
    ('integer_power_64_3_0','integer_power','64 -3 -0.5','-8',32),
    ('integer_power_64_3_1','integer_power','64 0 -0.5','1',32),
    ('integer_power_64_3_2','integer_power','64 1 -0.5','-1/2',32),
    ('integer_power_64_3_3','integer_power','64 2 -0.5','1/4',32),
    ('integer_power_64_3_4','integer_power','64 3 -0.5','-1/8',32),
    ('integer_power_64_3_5','integer_power','64 4 -0.5','1/16',32),
    ('integer_power_64_3_6','integer_power','64 7 -0.5','-1/128',32),
    ('integer_power_64_3_7','integer_power','64 16 -0.5','1/65536',32),
    ('integer_power_64_3_8','integer_power','64 31 -0.5','-1/2147483648',32),
    ('integer_power_64_3_9','integer_power','64 64 -0.5','1/18446744073709551616',32),
    ('integer_power_64_3_10','integer_power','64 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_64_4_0','integer_power','64 -3 0.0','inf',32),
    ('integer_power_64_4_1','integer_power','64 0 0.0','1',32),
    ('integer_power_64_4_2','integer_power','64 1 0.0','0.0',32),
    ('integer_power_64_4_3','integer_power','64 2 0.0','0.0',32),
    ('integer_power_64_4_4','integer_power','64 3 0.0','0.0',32),
    ('integer_power_64_4_5','integer_power','64 4 0.0','0.0',32),
    ('integer_power_64_4_6','integer_power','64 7 0.0','0.0',32),
    ('integer_power_64_4_7','integer_power','64 16 0.0','0.0',32),
    ('integer_power_64_4_8','integer_power','64 31 0.0','0.0',32),
    ('integer_power_64_4_9','integer_power','64 64 0.0','0.0',32),
    ('integer_power_64_4_10','integer_power','64 65 0.0','0.0',32),
    ('integer_power_64_5_0','integer_power','64 -3 -0.0','-inf',32),
    ('integer_power_64_5_1','integer_power','64 0 -0.0','1',32),
    ('integer_power_64_5_2','integer_power','64 1 -0.0','-0.0',32),
    ('integer_power_64_5_3','integer_power','64 2 -0.0','0.0',32),
    ('integer_power_64_5_4','integer_power','64 3 -0.0','-0.0',32),
    ('integer_power_64_5_5','integer_power','64 4 -0.0','0.0',32),
    ('integer_power_64_5_6','integer_power','64 7 -0.0','-0.0',32),
    ('integer_power_64_5_7','integer_power','64 16 -0.0','0.0',32),
    ('integer_power_64_5_8','integer_power','64 31 -0.0','-0.0',32),
    ('integer_power_64_5_9','integer_power','64 64 -0.0','0.0',32),
    ('integer_power_64_5_10','integer_power','64 65 -0.0','-0.0',32),
    ('integer_power_106_0_0','integer_power','106 -3 1.23456789','5389452168219166544368124157243/10141204801825835211973625643008',32),
    ('integer_power_106_0_1','integer_power','106 0 1.23456789','1',32),
    ('integer_power_106_0_2','integer_power','106 1 1.23456789','50080023256991958100535926982953/40564819207303340847894502572032',32),
    ('integer_power_106_0_3','integer_power','106 2 1.23456789','30913594321767744729573523622269/20282409603651670423947251286016',32),
    ('integer_power_106_0_4','integer_power','106 3 1.23456789','19082465457070392840424102829105/10141204801825835211973625643008',32),
    ('integer_power_106_0_5','integer_power','106 4 1.23456789','23558599115333280470473491334871/10141204801825835211973625643008',32),
    ('integer_power_106_0_6','integer_power','106 7 1.23456789','22164829653887760329498189789755/5070602400912917605986812821504',32),
    ('integer_power_106_0_7','integer_power','106 16 1.23456789','4614761004517607959899552658765/158456325028528675187087900672',32),
    ('integer_power_106_0_8','integer_power','106 31 1.23456789','27215347270310195091807846353419/39614081257132168796771975168',32),
    ('integer_power_106_0_9','integer_power','106 64 1.23456789','13914838643123554435101317482921/19342813113834066795298816',32),
    ('integer_power_106_0_10','integer_power','106 65 1.23456789','8589406491665754804121587730555/9671406556917033397649408',32),
    ('integer_power_106_1_0','integer_power','106 -3 -1.23456789','-5389452168219166544368124157243/10141204801825835211973625643008',32),
    ('integer_power_106_1_1','integer_power','106 0 -1.23456789','1',32),
    ('integer_power_106_1_2','integer_power','106 1 -1.23456789','-50080023256991958100535926982953/40564819207303340847894502572032',32),
    ('integer_power_106_1_3','integer_power','106 2 -1.23456789','30913594321767744729573523622269/20282409603651670423947251286016',32),
    ('integer_power_106_1_4','integer_power','106 3 -1.23456789','-19082465457070392840424102829105/10141204801825835211973625643008',32),
    ('integer_power_106_1_5','integer_power','106 4 -1.23456789','23558599115333280470473491334871/10141204801825835211973625643008',32),
    ('integer_power_106_1_6','integer_power','106 7 -1.23456789','-22164829653887760329498189789755/5070602400912917605986812821504',32),
    ('integer_power_106_1_7','integer_power','106 16 -1.23456789','4614761004517607959899552658765/158456325028528675187087900672',32),
    ('integer_power_106_1_8','integer_power','106 31 -1.23456789','-27215347270310195091807846353419/39614081257132168796771975168',32),
    ('integer_power_106_1_9','integer_power','106 64 -1.23456789','13914838643123554435101317482921/19342813113834066795298816',32),
    ('integer_power_106_1_10','integer_power','106 65 -1.23456789','-8589406491665754804121587730555/9671406556917033397649408',32),
    ('integer_power_106_2_0','integer_power','106 -3 1.5','12019205691052841732709482243565/40564819207303340847894502572032',32),
    ('integer_power_106_2_1','integer_power','106 0 1.5','1',32),
    ('integer_power_106_2_2','integer_power','106 1 1.5','3/2',32),
    ('integer_power_106_2_3','integer_power','106 2 1.5','9/4',32),
    ('integer_power_106_2_4','integer_power','106 3 1.5','27/8',32),
    ('integer_power_106_2_5','integer_power','106 4 1.5','81/16',32),
    ('integer_power_106_2_6','integer_power','106 7 1.5','2187/128',32),
    ('integer_power_106_2_7','integer_power','106 16 1.5','43046721/65536',32),
    ('integer_power_106_2_8','integer_power','106 31 1.5','617673396283947/2147483648',32),
    ('integer_power_106_2_9','integer_power','106 64 1.5','3433683820292512484657849089281/18446744073709551616',32),
    ('integer_power_106_2_10','integer_power','106 65 1.5','10301051460877537453973547267843/36893488147419103232',32),
    ('integer_power_106_3_0','integer_power','106 -3 -0.5','-8',32),
    ('integer_power_106_3_1','integer_power','106 0 -0.5','1',32),
    ('integer_power_106_3_2','integer_power','106 1 -0.5','-1/2',32),
    ('integer_power_106_3_3','integer_power','106 2 -0.5','1/4',32),
    ('integer_power_106_3_4','integer_power','106 3 -0.5','-1/8',32),
    ('integer_power_106_3_5','integer_power','106 4 -0.5','1/16',32),
    ('integer_power_106_3_6','integer_power','106 7 -0.5','-1/128',32),
    ('integer_power_106_3_7','integer_power','106 16 -0.5','1/65536',32),
    ('integer_power_106_3_8','integer_power','106 31 -0.5','-1/2147483648',32),
    ('integer_power_106_3_9','integer_power','106 64 -0.5','1/18446744073709551616',32),
    ('integer_power_106_3_10','integer_power','106 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_106_4_0','integer_power','106 -3 0.0','inf',32),
    ('integer_power_106_4_1','integer_power','106 0 0.0','1',32),
    ('integer_power_106_4_2','integer_power','106 1 0.0','0.0',32),
    ('integer_power_106_4_3','integer_power','106 2 0.0','0.0',32),
    ('integer_power_106_4_4','integer_power','106 3 0.0','0.0',32),
    ('integer_power_106_4_5','integer_power','106 4 0.0','0.0',32),
    ('integer_power_106_4_6','integer_power','106 7 0.0','0.0',32),
    ('integer_power_106_4_7','integer_power','106 16 0.0','0.0',32),
    ('integer_power_106_4_8','integer_power','106 31 0.0','0.0',32),
    ('integer_power_106_4_9','integer_power','106 64 0.0','0.0',32),
    ('integer_power_106_4_10','integer_power','106 65 0.0','0.0',32),
    ('integer_power_106_5_0','integer_power','106 -3 -0.0','-inf',32),
    ('integer_power_106_5_1','integer_power','106 0 -0.0','1',32),
    ('integer_power_106_5_2','integer_power','106 1 -0.0','-0.0',32),
    ('integer_power_106_5_3','integer_power','106 2 -0.0','0.0',32),
    ('integer_power_106_5_4','integer_power','106 3 -0.0','-0.0',32),
    ('integer_power_106_5_5','integer_power','106 4 -0.0','0.0',32),
    ('integer_power_106_5_6','integer_power','106 7 -0.0','-0.0',32),
    ('integer_power_106_5_7','integer_power','106 16 -0.0','0.0',32),
    ('integer_power_106_5_8','integer_power','106 31 -0.0','-0.0',32),
    ('integer_power_106_5_9','integer_power','106 64 -0.0','0.0',32),
    ('integer_power_106_5_10','integer_power','106 65 -0.0','-0.0',32),
    ('integer_power_256_0_0','integer_power','256 -3 1.23456789','30768332688159752849033380167208165647378228393180712835731464709418126028419/57896044618658097711785492504343953926634992332820282019728792003956564819968',32),
    ('integer_power_256_0_1','integer_power','256 0 1.23456789','1',32),
    ('integer_power_256_0_2','integer_power','256 1 1.23456789','17869149411050645580863210903424682758365744321124028330575378279143381970359/14474011154664524427946373126085988481658748083205070504932198000989141204992',32),
    ('integer_power_256_0_3','integer_power','256 2 1.23456789','11030339042247769098952059331833002183457488407404787042189333624016938043305/7237005577332262213973186563042994240829374041602535252466099000494570602496',32),
    ('integer_power_256_0_4','integer_power','256 3 1.23456789','108941619178979593229603560803647034703972034942633506516600212741669156195071/57896044618658097711785492504343953926634992332820282019728792003956564819968',32),
    ('integer_power_256_0_5','integer_power','256 4 1.23456789','33623956230744092191632488399461305984809882449533329795875093654508401310457/14474011154664524427946373126085988481658748083205070504932198000989141204992',32),
    ('integer_power_256_0_6','integer_power','256 7 1.23456789','63269403965463890526922447898470150193001716468450625863413765376618549103939/14474011154664524427946373126085988481658748083205070504932198000989141204992',32),
    ('integer_power_256_0_7','integer_power','256 16 1.23456789','26345627984348774655956527523025825252953403331220311226400335149087967972889/904625697166532776746648320380374280103671755200316906558262375061821325312',32),
    ('integer_power_256_0_8','integer_power','256 31 1.23456789','19421520798870834695380304937532427279914167250507496221884442343966066166349/28269553036454149273332760011886696253239742350009903329945699220681916416',32),
    ('integer_power_256_0_9','integer_power','256 64 1.23456789','19859921347773822571779464981010211040421246066416997601884818164018828139519/27606985387162255149739023449108101809804435888681546220650096895197184',32),
    ('integer_power_256_0_10','integer_power','256 65 1.23456789','49036842387774168659352295253869332625255124934774465178987999967572797152957/55213970774324510299478046898216203619608871777363092441300193790394368',32),
    ('integer_power_256_1_0','integer_power','256 -3 -1.23456789','-30768332688159752849033380167208165647378228393180712835731464709418126028419/57896044618658097711785492504343953926634992332820282019728792003956564819968',32),
    ('integer_power_256_1_1','integer_power','256 0 -1.23456789','1',32),
    ('integer_power_256_1_2','integer_power','256 1 -1.23456789','-17869149411050645580863210903424682758365744321124028330575378279143381970359/14474011154664524427946373126085988481658748083205070504932198000989141204992',32),
    ('integer_power_256_1_3','integer_power','256 2 -1.23456789','11030339042247769098952059331833002183457488407404787042189333624016938043305/7237005577332262213973186563042994240829374041602535252466099000494570602496',32),
    ('integer_power_256_1_4','integer_power','256 3 -1.23456789','-108941619178979593229603560803647034703972034942633506516600212741669156195071/57896044618658097711785492504343953926634992332820282019728792003956564819968',32),
    ('integer_power_256_1_5','integer_power','256 4 -1.23456789','33623956230744092191632488399461305984809882449533329795875093654508401310457/14474011154664524427946373126085988481658748083205070504932198000989141204992',32),
    ('integer_power_256_1_6','integer_power','256 7 -1.23456789','-63269403965463890526922447898470150193001716468450625863413765376618549103939/14474011154664524427946373126085988481658748083205070504932198000989141204992',32),
    ('integer_power_256_1_7','integer_power','256 16 -1.23456789','26345627984348774655956527523025825252953403331220311226400335149087967972889/904625697166532776746648320380374280103671755200316906558262375061821325312',32),
    ('integer_power_256_1_8','integer_power','256 31 -1.23456789','-19421520798870834695380304937532427279914167250507496221884442343966066166349/28269553036454149273332760011886696253239742350009903329945699220681916416',32),
    ('integer_power_256_1_9','integer_power','256 64 -1.23456789','19859921347773822571779464981010211040421246066416997601884818164018828139519/27606985387162255149739023449108101809804435888681546220650096895197184',32),
    ('integer_power_256_1_10','integer_power','256 65 -1.23456789','-49036842387774168659352295253869332625255124934774465178987999967572797152957/55213970774324510299478046898216203619608871777363092441300193790394368',32),
    ('integer_power_256_2_0','integer_power','256 -3 1.5','68617534362854041732486509634778019468604435357416630541900790523207780527369/231584178474632390847141970017375815706539969331281128078915168015826259279872',32),
    ('integer_power_256_2_1','integer_power','256 0 1.5','1',32),
    ('integer_power_256_2_2','integer_power','256 1 1.5','3/2',32),
    ('integer_power_256_2_3','integer_power','256 2 1.5','9/4',32),
    ('integer_power_256_2_4','integer_power','256 3 1.5','27/8',32),
    ('integer_power_256_2_5','integer_power','256 4 1.5','81/16',32),
    ('integer_power_256_2_6','integer_power','256 7 1.5','2187/128',32),
    ('integer_power_256_2_7','integer_power','256 16 1.5','43046721/65536',32),
    ('integer_power_256_2_8','integer_power','256 31 1.5','617673396283947/2147483648',32),
    ('integer_power_256_2_9','integer_power','256 64 1.5','3433683820292512484657849089281/18446744073709551616',32),
    ('integer_power_256_2_10','integer_power','256 65 1.5','10301051460877537453973547267843/36893488147419103232',32),
    ('integer_power_256_3_0','integer_power','256 -3 -0.5','-8',32),
    ('integer_power_256_3_1','integer_power','256 0 -0.5','1',32),
    ('integer_power_256_3_2','integer_power','256 1 -0.5','-1/2',32),
    ('integer_power_256_3_3','integer_power','256 2 -0.5','1/4',32),
    ('integer_power_256_3_4','integer_power','256 3 -0.5','-1/8',32),
    ('integer_power_256_3_5','integer_power','256 4 -0.5','1/16',32),
    ('integer_power_256_3_6','integer_power','256 7 -0.5','-1/128',32),
    ('integer_power_256_3_7','integer_power','256 16 -0.5','1/65536',32),
    ('integer_power_256_3_8','integer_power','256 31 -0.5','-1/2147483648',32),
    ('integer_power_256_3_9','integer_power','256 64 -0.5','1/18446744073709551616',32),
    ('integer_power_256_3_10','integer_power','256 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_256_4_0','integer_power','256 -3 0.0','inf',32),
    ('integer_power_256_4_1','integer_power','256 0 0.0','1',32),
    ('integer_power_256_4_2','integer_power','256 1 0.0','0.0',32),
    ('integer_power_256_4_3','integer_power','256 2 0.0','0.0',32),
    ('integer_power_256_4_4','integer_power','256 3 0.0','0.0',32),
    ('integer_power_256_4_5','integer_power','256 4 0.0','0.0',32),
    ('integer_power_256_4_6','integer_power','256 7 0.0','0.0',32),
    ('integer_power_256_4_7','integer_power','256 16 0.0','0.0',32),
    ('integer_power_256_4_8','integer_power','256 31 0.0','0.0',32),
    ('integer_power_256_4_9','integer_power','256 64 0.0','0.0',32),
    ('integer_power_256_4_10','integer_power','256 65 0.0','0.0',32),
    ('integer_power_256_5_0','integer_power','256 -3 -0.0','-inf',32),
    ('integer_power_256_5_1','integer_power','256 0 -0.0','1',32),
    ('integer_power_256_5_2','integer_power','256 1 -0.0','-0.0',32),
    ('integer_power_256_5_3','integer_power','256 2 -0.0','0.0',32),
    ('integer_power_256_5_4','integer_power','256 3 -0.0','-0.0',32),
    ('integer_power_256_5_5','integer_power','256 4 -0.0','0.0',32),
    ('integer_power_256_5_6','integer_power','256 7 -0.0','-0.0',32),
    ('integer_power_256_5_7','integer_power','256 16 -0.0','0.0',32),
    ('integer_power_256_5_8','integer_power','256 31 -0.0','-0.0',32),
    ('integer_power_256_5_9','integer_power','256 64 -0.0','0.0',32),
    ('integer_power_256_5_10','integer_power','256 65 -0.0','-0.0',32),
    ('integer_power_1024_0_0','integer_power','1024 -3 1.23456789','95536786336590646086677848550653683916284548026194310689230613907552906760657079254982315936228109629486610544546728149507367395190552755483507921313573336366155040377160359404077117500282978564892476573200764928684483234183585619792723483186818600597980119794667499335237046811992970814608711892492525651865/179769313486231590772930519078902473361797697894230657273430081157732675805500963132708477322407536021120113879871393357658789768814416622492847430639474124377767893424865485276302219601246094119453082952085005768838150682342462881473913110540827237163350510684586298239947245938479716304835356329624224137216',32),
    ('integer_power_1024_0_1','integer_power','1024 0 1.23456789','1',32),
    ('integer_power_1024_0_2','integer_power','1024 1 1.23456789','110968711018722739535940150027922685027027895248068892861685864178715393376625687223857847416518760732846627214616269784462413712419401065605960596268248460221329235547640527845695249127713515893897300287075278336336171719700797328492284499461862920519643612653146080870501192564789986583129591330631161442985/89884656743115795386465259539451236680898848947115328636715040578866337902750481566354238661203768010560056939935696678829394884407208311246423715319737062188883946712432742638151109800623047059726541476042502884419075341171231440736956555270413618581675255342293149119973622969239858152417678164812112068608',32),
    ('integer_power_1024_0_3','integer_power','1024 2 1.23456789','136998407418404283043905210186255950336952421607549439634887579181943246111500749995758140344953517583365314253965385347474516881248686768628902344758033375531195367325363560940946229298625615841610253892110920646853257850668684789154356555780338241255174118425171858922064020547196462029062609165619605350915/89884656743115795386465259539451236680898848947115328636715040578866337902750481566354238661203768010560056939935696678829394884407208311246423715319737062188883946712432742638151109800623047059726541476042502884419075341171231440736956555270413618581675255342293149119973622969239858152417678164812112068608',32),
    ('integer_power_1024_0_4','integer_power','1024 3 1.23456789','169133834779899722884476832699652515607436140174422719760725529017859599451626185655680636275993136350973215117704969921468531134852571789217102160783977824979125493816649034913750400908660406449527345349947666948943061684325973269221388857377399485992711262966774544756790252291868981542684944075493656720713/89884656743115795386465259539451236680898848947115328636715040578866337902750481566354238661203768010560056939935696678829394884407208311246423715319737062188883946712432742638151109800623047059726541476042502884419075341171231440736956555270413618581675255342293149119973622969239858152417678164812112068608',32),
    ('integer_power_1024_0_5','integer_power','1024 4 1.23456789','104403600765914707646536638549946504963332251942440644551530110614356349005619648546840954820555151999651650817190563179230435092277122507443641283276758124595634127473214222952002582218229480358467683122993101397789686696879081445589525992260963508554553049650062994913050552472270176349800748171025102243037/44942328371557897693232629769725618340449424473557664318357520289433168951375240783177119330601884005280028469967848339414697442203604155623211857659868531094441973356216371319075554900311523529863270738021251442209537670585615720368478277635206809290837627671146574559986811484619929076208839082406056034304',32),
    ('integer_power_1024_0_6','integer_power','1024 7 1.23456789','98226894345464908309719780182711966528530566420749571299348537932588214546278651136133029994635432133002753086167365768562479451570068119871539144150237460979164454422238739650068280526496186452766314273867910850684077415504614996441801817666602307471485535701270372052036642776943952629127734673394328508661/22471164185778948846616314884862809170224712236778832159178760144716584475687620391588559665300942002640014234983924169707348721101802077811605928829934265547220986678108185659537777450155761764931635369010625721104768835292807860184239138817603404645418813835573287279993405742309964538104419541203028017152',32),
    ('integer_power_1024_0_7','integer_power','1024 16 1.23456789','40902064098725331228408259420672891810468330345479301306806568408892798651559080911425742083418953763277857564008826359065565717928108421749625327992193069504900184529057426000875779857311632032462882373665094483587162443607764783591448845593239933244641271178527306741376535545853764759472118429222626067101/1404447761611184302913519680303925573139044514798677009948672509044786529730476274474284979081308875165000889686495260606709295068862629863225370551870891596701311667381761603721111090634735110308227210563164107569048052205800491261514946176100212790338675864723330454999587858894372783631526221325189251072',32),
    ('integer_power_1024_0_8','integer_power','1024 31 1.23456789','30152262420241488874121438373584515033984623679679223404012434723965140946224111277565017268529339791246048384417947903378977177111977863261304747060784333825679058705102159587701413340787907340069075019882487877818707586841574669183804275475248865433353242761357559923517219013813650862928046595066675826459/43888992550349509466047490009497674160595141087458656560896015907649579054077383577321405596290902348906277802702976893959665470901957183225792829745965362396915989605680050116284721582335472197132100330098878361532751631431265351922342068003131649698083620772604076718737120590449149488485194416412164096',32),
    ('integer_power_1024_0_9','integer_power','1024 64 1.23456789','61665774408175878534634279493668862886788448288033032558357170267120665746932546286327853031694033598428499140820428277243567606924503735551318100440098760465770048740797325589800984924400591094480103865938786462457607459361167670781452672311991047999518231900358780905143381536047649763529700774771379007963/85720688574901385675874003924800144844912384936442688595500031069628084089994889799455870305255668650207573833404251746014971622855385123487876620597588598431476542198593847883368596840498969135023633457224371799868655530139190140473324351568616503316569571821492337341283438653220995094697645344555008',32),
    ('integer_power_1024_0_10','integer_power','1024 65 1.23456789','152261169992635386222799468712338072825683446958662106511744627126099793373171575282078226731137212370401959000298978014265852553106267932193417547958281596199682292598246622342087214956078094524530184953505780944233705311103555038505745353582152419655307889147513260770070309380846611816039723275681733228503/171441377149802771351748007849600289689824769872885377191000062139256168179989779598911740610511337300415147666808503492029943245710770246975753241195177196862953084397187695766737193680997938270047266914448743599737311060278380280946648703137233006633139143642984674682566877306441990189395290689110016',32),
    ('integer_power_1024_1_0','integer_power','1024 -3 -1.23456789','-95536786336590646086677848550653683916284548026194310689230613907552906760657079254982315936228109629486610544546728149507367395190552755483507921313573336366155040377160359404077117500282978564892476573200764928684483234183585619792723483186818600597980119794667499335237046811992970814608711892492525651865/179769313486231590772930519078902473361797697894230657273430081157732675805500963132708477322407536021120113879871393357658789768814416622492847430639474124377767893424865485276302219601246094119453082952085005768838150682342462881473913110540827237163350510684586298239947245938479716304835356329624224137216',32),
    ('integer_power_1024_1_1','integer_power','1024 0 -1.23456789','1',32),
    ('integer_power_1024_1_2','integer_power','1024 1 -1.23456789','-110968711018722739535940150027922685027027895248068892861685864178715393376625687223857847416518760732846627214616269784462413712419401065605960596268248460221329235547640527845695249127713515893897300287075278336336171719700797328492284499461862920519643612653146080870501192564789986583129591330631161442985/89884656743115795386465259539451236680898848947115328636715040578866337902750481566354238661203768010560056939935696678829394884407208311246423715319737062188883946712432742638151109800623047059726541476042502884419075341171231440736956555270413618581675255342293149119973622969239858152417678164812112068608',32),
    ('integer_power_1024_1_3','integer_power','1024 2 -1.23456789','136998407418404283043905210186255950336952421607549439634887579181943246111500749995758140344953517583365314253965385347474516881248686768628902344758033375531195367325363560940946229298625615841610253892110920646853257850668684789154356555780338241255174118425171858922064020547196462029062609165619605350915/89884656743115795386465259539451236680898848947115328636715040578866337902750481566354238661203768010560056939935696678829394884407208311246423715319737062188883946712432742638151109800623047059726541476042502884419075341171231440736956555270413618581675255342293149119973622969239858152417678164812112068608',32),
    ('integer_power_1024_1_4','integer_power','1024 3 -1.23456789','-169133834779899722884476832699652515607436140174422719760725529017859599451626185655680636275993136350973215117704969921468531134852571789217102160783977824979125493816649034913750400908660406449527345349947666948943061684325973269221388857377399485992711262966774544756790252291868981542684944075493656720713/89884656743115795386465259539451236680898848947115328636715040578866337902750481566354238661203768010560056939935696678829394884407208311246423715319737062188883946712432742638151109800623047059726541476042502884419075341171231440736956555270413618581675255342293149119973622969239858152417678164812112068608',32),
    ('integer_power_1024_1_5','integer_power','1024 4 -1.23456789','104403600765914707646536638549946504963332251942440644551530110614356349005619648546840954820555151999651650817190563179230435092277122507443641283276758124595634127473214222952002582218229480358467683122993101397789686696879081445589525992260963508554553049650062994913050552472270176349800748171025102243037/44942328371557897693232629769725618340449424473557664318357520289433168951375240783177119330601884005280028469967848339414697442203604155623211857659868531094441973356216371319075554900311523529863270738021251442209537670585615720368478277635206809290837627671146574559986811484619929076208839082406056034304',32),
    ('integer_power_1024_1_6','integer_power','1024 7 -1.23456789','-98226894345464908309719780182711966528530566420749571299348537932588214546278651136133029994635432133002753086167365768562479451570068119871539144150237460979164454422238739650068280526496186452766314273867910850684077415504614996441801817666602307471485535701270372052036642776943952629127734673394328508661/22471164185778948846616314884862809170224712236778832159178760144716584475687620391588559665300942002640014234983924169707348721101802077811605928829934265547220986678108185659537777450155761764931635369010625721104768835292807860184239138817603404645418813835573287279993405742309964538104419541203028017152',32),
    ('integer_power_1024_1_7','integer_power','1024 16 -1.23456789','40902064098725331228408259420672891810468330345479301306806568408892798651559080911425742083418953763277857564008826359065565717928108421749625327992193069504900184529057426000875779857311632032462882373665094483587162443607764783591448845593239933244641271178527306741376535545853764759472118429222626067101/1404447761611184302913519680303925573139044514798677009948672509044786529730476274474284979081308875165000889686495260606709295068862629863225370551870891596701311667381761603721111090634735110308227210563164107569048052205800491261514946176100212790338675864723330454999587858894372783631526221325189251072',32),
    ('integer_power_1024_1_8','integer_power','1024 31 -1.23456789','-30152262420241488874121438373584515033984623679679223404012434723965140946224111277565017268529339791246048384417947903378977177111977863261304747060784333825679058705102159587701413340787907340069075019882487877818707586841574669183804275475248865433353242761357559923517219013813650862928046595066675826459/43888992550349509466047490009497674160595141087458656560896015907649579054077383577321405596290902348906277802702976893959665470901957183225792829745965362396915989605680050116284721582335472197132100330098878361532751631431265351922342068003131649698083620772604076718737120590449149488485194416412164096',32),
    ('integer_power_1024_1_9','integer_power','1024 64 -1.23456789','61665774408175878534634279493668862886788448288033032558357170267120665746932546286327853031694033598428499140820428277243567606924503735551318100440098760465770048740797325589800984924400591094480103865938786462457607459361167670781452672311991047999518231900358780905143381536047649763529700774771379007963/85720688574901385675874003924800144844912384936442688595500031069628084089994889799455870305255668650207573833404251746014971622855385123487876620597588598431476542198593847883368596840498969135023633457224371799868655530139190140473324351568616503316569571821492337341283438653220995094697645344555008',32),
    ('integer_power_1024_1_10','integer_power','1024 65 -1.23456789','-152261169992635386222799468712338072825683446958662106511744627126099793373171575282078226731137212370401959000298978014265852553106267932193417547958281596199682292598246622342087214956078094524530184953505780944233705311103555038505745353582152419655307889147513260770070309380846611816039723275681733228503/171441377149802771351748007849600289689824769872885377191000062139256168179989779598911740610511337300415147666808503492029943245710770246975753241195177196862953084397187695766737193680997938270047266914448743599737311060278380280946648703137233006633139143642984674682566877306441990189395290689110016',32),
    ('integer_power_1024_2_0','integer_power','1024 -3 1.5','26632490886849124558952669493170736794340399688034171447915567578923359378592735278919774418134449780906683537758724941875376262046580240369310730465107277685595243470350442263155884385369791721400456733642223076864911212198883389847987127487529961061237112694012784924436629027922920934049682419203588761069/89884656743115795386465259539451236680898848947115328636715040578866337902750481566354238661203768010560056939935696678829394884407208311246423715319737062188883946712432742638151109800623047059726541476042502884419075341171231440736956555270413618581675255342293149119973622969239858152417678164812112068608',32),
    ('integer_power_1024_2_1','integer_power','1024 0 1.5','1',32),
    ('integer_power_1024_2_2','integer_power','1024 1 1.5','3/2',32),
    ('integer_power_1024_2_3','integer_power','1024 2 1.5','9/4',32),
    ('integer_power_1024_2_4','integer_power','1024 3 1.5','27/8',32),
    ('integer_power_1024_2_5','integer_power','1024 4 1.5','81/16',32),
    ('integer_power_1024_2_6','integer_power','1024 7 1.5','2187/128',32),
    ('integer_power_1024_2_7','integer_power','1024 16 1.5','43046721/65536',32),
    ('integer_power_1024_2_8','integer_power','1024 31 1.5','617673396283947/2147483648',32),
    ('integer_power_1024_2_9','integer_power','1024 64 1.5','3433683820292512484657849089281/18446744073709551616',32),
    ('integer_power_1024_2_10','integer_power','1024 65 1.5','10301051460877537453973547267843/36893488147419103232',32),
    ('integer_power_1024_3_0','integer_power','1024 -3 -0.5','-8',32),
    ('integer_power_1024_3_1','integer_power','1024 0 -0.5','1',32),
    ('integer_power_1024_3_2','integer_power','1024 1 -0.5','-1/2',32),
    ('integer_power_1024_3_3','integer_power','1024 2 -0.5','1/4',32),
    ('integer_power_1024_3_4','integer_power','1024 3 -0.5','-1/8',32),
    ('integer_power_1024_3_5','integer_power','1024 4 -0.5','1/16',32),
    ('integer_power_1024_3_6','integer_power','1024 7 -0.5','-1/128',32),
    ('integer_power_1024_3_7','integer_power','1024 16 -0.5','1/65536',32),
    ('integer_power_1024_3_8','integer_power','1024 31 -0.5','-1/2147483648',32),
    ('integer_power_1024_3_9','integer_power','1024 64 -0.5','1/18446744073709551616',32),
    ('integer_power_1024_3_10','integer_power','1024 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_1024_4_0','integer_power','1024 -3 0.0','inf',32),
    ('integer_power_1024_4_1','integer_power','1024 0 0.0','1',32),
    ('integer_power_1024_4_2','integer_power','1024 1 0.0','0.0',32),
    ('integer_power_1024_4_3','integer_power','1024 2 0.0','0.0',32),
    ('integer_power_1024_4_4','integer_power','1024 3 0.0','0.0',32),
    ('integer_power_1024_4_5','integer_power','1024 4 0.0','0.0',32),
    ('integer_power_1024_4_6','integer_power','1024 7 0.0','0.0',32),
    ('integer_power_1024_4_7','integer_power','1024 16 0.0','0.0',32),
    ('integer_power_1024_4_8','integer_power','1024 31 0.0','0.0',32),
    ('integer_power_1024_4_9','integer_power','1024 64 0.0','0.0',32),
    ('integer_power_1024_4_10','integer_power','1024 65 0.0','0.0',32),
    ('integer_power_1024_5_0','integer_power','1024 -3 -0.0','-inf',32),
    ('integer_power_1024_5_1','integer_power','1024 0 -0.0','1',32),
    ('integer_power_1024_5_2','integer_power','1024 1 -0.0','-0.0',32),
    ('integer_power_1024_5_3','integer_power','1024 2 -0.0','0.0',32),
    ('integer_power_1024_5_4','integer_power','1024 3 -0.0','-0.0',32),
    ('integer_power_1024_5_5','integer_power','1024 4 -0.0','0.0',32),
    ('integer_power_1024_5_6','integer_power','1024 7 -0.0','-0.0',32),
    ('integer_power_1024_5_7','integer_power','1024 16 -0.0','0.0',32),
    ('integer_power_1024_5_8','integer_power','1024 31 -0.0','-0.0',32),
    ('integer_power_1024_5_9','integer_power','1024 64 -0.0','0.0',32),
    ('integer_power_1024_5_10','integer_power','1024 65 -0.0','-0.0',32),
    ('integer_power_4096_0_0','integer_power','4096 -3 1.23456789','555031086679435709770994183567212431588540387080416776313306342163199182923706119833374997740544600513902313504696791631288775439802810933849803815564938230936967357483481031942299281627613186837452155660082534812602645295734845862014813698367446073883762907777793766140603245208758822655279772199004684124611529901807339201008216624176178232929999962175643395011851058405842499660624011605295170506566577145666395737025227802253115668164577602396789921212697824444597278390036564904801625874607754454730090792343914463409188608019662730507773834975252466289210719423885759189976128199989628195774922278580755722740547434612798317536703381537816277753943204041443651683387267113284034748961986181694370280539995180484038899937841515565986330104368567813143739277710988273571043191183950263715650019841723657764364925487112039777524309054640649477543580452572524675282642507042366269138557396921294108933350801400909206033471504135964488731018478675756019590920388492594532277024264580929336791899187416412514882763792551360598921910161057892404365165942602968559115367964126345766598693191030031622143237250331739617160335365910018369186825189191119662231414429808716306344436294058387295320008140761911243632762321104660884756982563/1044388881413152506691752710716624382579964249047383780384233483283953907971557456848826811934997558340890106714439262837987573438185793607263236087851365277945956976543709998340361590134383718314428070011855946226376318839397712745672334684344586617496807908705803704071284048740118609114467977783598029006686938976881787785946905630190260940599579453432823469303026696443059025015972399867714215541693835559885291486318237914434496734087811872639496475100189041349008417061675093668333850551032972088269550769983616369411933015213796825837188091833656751221318492846368125550225998300412344784862595674492194617023806505913245610825731835380087608622102834270197698202313169017678006675195485079921636419370285375124784014907159135459982790513399611551794271106831134090584272884279791554849782954323534517065223269061394905987693002122963395687782878948440616007412945674919823050571642377154816321380631045902916136926708342856440730447899971901781465763473223850267253059899795996090799469201774624817718449867455659250178329070473119433165550807568221846571746373296884912819520317457002440926616910874148385078411929804522981857338977648103126085903001302413467189726673216491511131602920781738033436090243804708340403154190336',32),
    ('integer_power_4096_0_1','integer_power','4096 0 1.23456789','1',32),
    ('integer_power_4096_0_2','integer_power','4096 1 1.23456789','322342244416423977108662006117800837981074804805465775942296630181305311755424967378905541546504188189016149942080028313762432596450270160423615512887628666203250909640586886355740927542312730892449454737827317629162718573880620773812700215656278083321317805396559177422367389410936347401045874951215873819736072535811926881581060733973277686996359535177978531809979359810344471414856565500730054551078541398293638238074717712635349294053670244580372973481719480844842018761018055063916820422591028417860958261336637148938587670853458761540628696517050961584889523682830197730949399936220913657750079670445238882452109719443397039202221227427755526747933825866994415538121640548342027350100501338161334009902282086066415771997414999939763783280109943790079569748612119450129923660482379107377678952219293096518845420916007147385493628899678109990375301910375437523643006175142597965679398955849651447306111889302214080003139350871418151374780655810460407857179594260080529636564133688581066637276388720704188075316733878227262910461064915090080297520296823919043496163424071887598107287283755417304905771124053856828290625182399512542030815662443959718569306765646961524001272157400859525163632556836868617985845535891086969230954527/261097220353288126672938177679156095644991062261845945096058370820988476992889364212206702983749389585222526678609815709496893359546448401815809021962841319486489244135927499585090397533595929578607017502963986556594079709849428186418083671086146654374201977176450926017821012185029652278616994445899507251671734744220446946486726407547565235149894863358205867325756674110764756253993099966928553885423458889971322871579559478608624183521952968159874118775047260337252104265418773417083462637758243022067387692495904092352983253803449206459297022958414187805329623211592031387556499575103086196215648918623048654255951626478311402706432958845021902155525708567549424550578292254419501668798871269980409104842571343781196003726789783864995697628349902887948567776707783522646068221069947888712445738580883629266305817265348726496923250530740848921945719737110154001853236418729955762642910594288704080345157761475729034231677085714110182611974992975445366440868305962566813264974948999022699867300443656204429612466863914812544582267618279858291387701892055461642936593324221228204880079364250610231654227718537096269602982451130745464334744412025781521475750325603366797431668304122877782900730195434508359022560951177085100788547584',32),
    ('integer_power_4096_0_3','integer_power','4096 2 1.23456789','397953384547048830764449153616020471986527381700845743472293912477044416179687198030294244936375012488676589409917362766461944371866831521884144509916947529538061786655560010649876866302555913898029140267329974709795219936419607100616112560445316198579243515027860676930467746749868029335216189631726434276137803427424280007027810014303240750419176029026057730481944099184607774247804784722883096906709932078369026560003221908833849517372829220607374997284352373038512028485130474492163604124627114286768641554076440704660727920385569082437227119132505954666328115136216706440980988376026387948320698006073473927654859122381726657120133544058694268093035225260242716232682048335105059703935867224996014608190299501179813319497569721929984301022542612272937137356651894737974860079382807156775344537138783495460837336536436811172627886039118625930005556787605173011390771246902767619607107985391507344536152739279748009077766941781296368450463553456736345656777633036723730703495449377589444532331706569739568786306941225734548911843175839375789592840205082079435059876701551605480312481655529756818187004505446098270864849438215831336043520407362391592999102872427493773597434924678127028167667750429397963914001373110978509409954453/261097220353288126672938177679156095644991062261845945096058370820988476992889364212206702983749389585222526678609815709496893359546448401815809021962841319486489244135927499585090397533595929578607017502963986556594079709849428186418083671086146654374201977176450926017821012185029652278616994445899507251671734744220446946486726407547565235149894863358205867325756674110764756253993099966928553885423458889971322871579559478608624183521952968159874118775047260337252104265418773417083462637758243022067387692495904092352983253803449206459297022958414187805329623211592031387556499575103086196215648918623048654255951626478311402706432958845021902155525708567549424550578292254419501668798871269980409104842571343781196003726789783864995697628349902887948567776707783522646068221069947888712445738580883629266305817265348726496923250530740848921945719737110154001853236418729955762642910594288704080345157761475729034231677085714110182611974992975445366440868305962566813264974948999022699867300443656204429612466863914812544582267618279858291387701892055461642936593324221228204880079364250610231654227718537096269602982451130745464334744412025781521475750325603366797431668304122877782900730195434508359022560951177085100788547584',32),
    ('integer_power_4096_0_4','integer_power','4096 3 1.23456789','982600940557217361447666157184032528594422436107275481468142337973258796638476569864545044100487366833738211760396047249910970856946019105915994224126499973565035229281969758232792023181917112456223021716703205622450494017982976985673303567502942959325595328288258494264038485636077861509671907854960762043030250653259923006091017161358443506814037531386557694678564819256583880661417380414468039329564815376070727523074272130381555918480984228431182937672197278397297367493014852536978484557872387043609633443164944598926216069069000017107527083836393013729688710302792243707182616699010848707359426361370671783669744149932120107275113492013528437429425643490425102134502050907897332974024256590566970026485349547279229280892021023461974892493050550537776211538083814302327451762497729467634072618476909154315821056402017404175439270044950278948212495863097793195515300847522837710597339869053888092527002232100637238597679158453375798125102717425970393087597253234684617455085185125384827645105583519805034572041642642818231500392051213834294949433382190700169908528006189450607883634036262157414484487555418166101988531292211608514270259874978656508645282410211500332116645888744368428633856281737336876559209633317446948395185229/522194440706576253345876355358312191289982124523691890192116741641976953985778728424413405967498779170445053357219631418993786719092896803631618043925682638972978488271854999170180795067191859157214035005927973113188159419698856372836167342172293308748403954352901852035642024370059304557233988891799014503343469488440893892973452815095130470299789726716411734651513348221529512507986199933857107770846917779942645743159118957217248367043905936319748237550094520674504208530837546834166925275516486044134775384991808184705966507606898412918594045916828375610659246423184062775112999150206172392431297837246097308511903252956622805412865917690043804311051417135098849101156584508839003337597742539960818209685142687562392007453579567729991395256699805775897135553415567045292136442139895777424891477161767258532611634530697452993846501061481697843891439474220308003706472837459911525285821188577408160690315522951458068463354171428220365223949985950890732881736611925133626529949897998045399734600887312408859224933727829625089164535236559716582775403784110923285873186648442456409760158728501220463308455437074192539205964902261490928669488824051563042951500651206733594863336608245755565801460390869016718045121902354170201577095168',32),
    ('integer_power_4096_0_5','integer_power','4096 4 1.23456789','606543784947869631096906276549549690259090386356809452402429294205656494494951555836054480452547818221792082452702666808831444989355669325745197753266020082724620660395153809732634088434265247839985986645107227160772421514619432976560625307330790429042478023719346300519065548045263976679853930936386667014127972877583112383596122102426041566945803468752355653741289998568916065078088929873808566393768924368537597284463365228645481192598040352008781764782983052827346996344202968117619337328005047880846241571800790287731617419037304807765201807504874414085501410717669740710971110471388294287876977237283883885923846246010770582032605256672836827226121520297933176772613346595017697353184275633917429044645631053248486667068539856385545419129061128920380371385382894633188112105751801499323910162349906374182683797609904809208074624721267235518003060144669185704521841215020740739592294260875367459343592956854886991655481658774379911234187008942923249698312763047870131493490843385252866051915834536632237371491251874839063858485274419917672162679813673368143193306456803608488617057718840177583023984619511931696100752940812329478484334811802031880456486531814463209377773374372154840160557766153854760956446948536197089633591357/261097220353288126672938177679156095644991062261845945096058370820988476992889364212206702983749389585222526678609815709496893359546448401815809021962841319486489244135927499585090397533595929578607017502963986556594079709849428186418083671086146654374201977176450926017821012185029652278616994445899507251671734744220446946486726407547565235149894863358205867325756674110764756253993099966928553885423458889971322871579559478608624183521952968159874118775047260337252104265418773417083462637758243022067387692495904092352983253803449206459297022958414187805329623211592031387556499575103086196215648918623048654255951626478311402706432958845021902155525708567549424550578292254419501668798871269980409104842571343781196003726789783864995697628349902887948567776707783522646068221069947888712445738580883629266305817265348726496923250530740848921945719737110154001853236418729955762642910594288704080345157761475729034231677085714110182611974992975445366440868305962566813264974948999022699867300443656204429612466863914812544582267618279858291387701892055461642936593324221228204880079364250610231654227718537096269602982451130745464334744412025781521475750325603366797431668304122877782900730195434508359022560951177085100788547584',32),
    ('integer_power_4096_0_6','integer_power','4096 7 1.23456789','142664888573996090982756643053851280506618879179794118774860776645127936527475053506427399668614508751468258210418091468042491927396307978856066352645500615237782927633538531510183159049240628504946869997610895927150592032662333880441220933673023137231441691382719123438126850511808728716849669109214374928087938102306405951354996957515949158588606397022458416327815963734297036715729580574361339408273880216325786232998031371250241914569186489219069971189298938286587169503394194402899500450340942406848906900876764968761795671874058678601942184257007923022191939507052672856437863475716751088179435788268515745586752906010128163038330563533795275918540764488742114415825599338071457719608780367251738842173496618651431379002573616187665143479163613423553110735671498575713665823306822742517308609170250737047582367560926970369361997463093194610457597896474382307368401827450329355794938802091847879154295742786489641402886998046024364315812746089370731933870031978341929468854439906801142040202946760861301426332937701552775912673934189661728274652288981690769858065648208926334658495488914060715552322204811462206049696778580277901590184275593671145347361245277578434901266243466119606777637327339016745754581121280550724511055829/32637152544161015834117272209894511955623882782730743137007296352623559624111170526525837872968673698152815834826226963687111669943306050226976127745355164935811155516990937448136299691699491197325877187870498319574259963731178523302260458885768331796775247147056365752227626523128706534827124305737438406458966843027555868310840800943445654393736857919775733415719584263845594531749137495866069235677932361246415358947444934826078022940244121019984264846880907542156513033177346677135432829719780377758423461561988011544122906725431150807412127869801773475666202901449003923444562446887885774526956114827881081781993953309788925338304119855627737769440713570943678068822286531802437708599858908747551138105321417972649500465848722983124462203543737860993570972088472940330758527633743486089055717322610453658288227158168590812115406316342606115243214967138769250231654552341244470330363824286088010043144720184466129278959635714263772826496874121930670805108538245320851658121868624877837483412555457025553701558357989351568072783452284982286423462736506932705367074165527653525610009920531326278956778464817137033700372806391343183041843051503222690184468790700420849678958538015359722862591274429313544877820118897135637598568448',32),
    ('integer_power_4096_0_7','integer_power','4096 16 1.23456789','950499507243844018255363864638667851563588361251300078584595397382741645914513946922392589011864736614499047321657461751298686696898834110871281197995552607003827934565701268598685157495167220352405815324271681973623256137504799768193495995207116766367956347328963860722237801041602158881489970657781024216293274338761518875220680300630424962424095440786919087683302472038699120531612407152339668828351892724156994806097387450609076149465047178176755330654822587677111278200287888588375027480061297815183765791779048084473963173260916019643063660179167128362957088635770235767574995491781144674143774363896725301202730070953830982990922320868536972160988762919976107292656320161761685284450640934313845134131446046707228501020564241427257765779045491220861725505516550005182313812455427122564975431699156946620773491095226946744125555839180040597466419997058651067409718034282065625081116927484376617523173511037340957621450297844363874418746025073937054099376907963432234859447026542651053788218393030397311119207149076366092475521175551885264887903775242303885852693603535014334596599745644867853451534527231128739323269944938020868347531429007435466794315574508977937013079829308239376155196467984472924443514345920101812737137857/32637152544161015834117272209894511955623882782730743137007296352623559624111170526525837872968673698152815834826226963687111669943306050226976127745355164935811155516990937448136299691699491197325877187870498319574259963731178523302260458885768331796775247147056365752227626523128706534827124305737438406458966843027555868310840800943445654393736857919775733415719584263845594531749137495866069235677932361246415358947444934826078022940244121019984264846880907542156513033177346677135432829719780377758423461561988011544122906725431150807412127869801773475666202901449003923444562446887885774526956114827881081781993953309788925338304119855627737769440713570943678068822286531802437708599858908747551138105321417972649500465848722983124462203543737860993570972088472940330758527633743486089055717322610453658288227158168590812115406316342606115243214967138769250231654552341244470330363824286088010043144720184466129278959635714263772826496874121930670805108538245320851658121868624877837483412555457025553701558357989351568072783452284982286423462736506932705367074165527653525610009920531326278956778464817137033700372806391343183041843051503222690184468790700420849678958538015359722862591274429313544877820118897135637598568448',32),
    ('integer_power_4096_0_8','integer_power','4096 31 1.23456789','700691058122412942826582501856504215937522938358994896101269851392906584662034103191416845726081532774089382502204401635494413467076696326861073147858144832895797510158737507305716137918561110224151365345177644262228086312492143600310194796500320488545075965291138013146460386032254460828046985300195474131764405812370645209670512463830033890242099724327037448691882286986439596835721294011380823619108806760112535429162908083810419883273942319815988076517807751660175315161070228986025005784986280561907797306593834753188734668594382049329310978859579414518871547536521924745375075230316620155596407042279359678391585032942081031775855296117142644057811362538572770445246459579686240221971205932349841303610994714894557345767706531820493916198509309461935547186682672859132069823337862215085667866954153558807219711384505448727565153322442437046564837735005500519634904205397017141414440159425493080586077947194553756923763004530535886585535175860771928768254073775292665337862319534500428894552093202238822629254799511632253184803642052181798393575094575193716629945668156257215793069903325532604914317239630748108897093173327253988511969131667265964370857272602334181660147008149268217463823251599286749844572984808906783300985093/1019911017005031744816164756559203498613246336960335723031478011019486238253474078953932433530271053067275494838319592615222239685728314069593003992042348904244098609905966795254259365365609099916433662120953072486695623866599328853195639340180260368649226473345511429757113328847772079213347634554294950201842713844611120884713775029482676699804276809992991669241237008245174829117160546745814663614935386288950479967107654213314938216882628781874508276465028360692391032286792083660482275928743136804950733173812125360753840835169723462731628995931305421114568840670281372607642576465246430453967378588371283805687311040930903916822003745488366805295022299091989939650696454118826178393745590898360973065791294311645296889557772593222639443860741808156049092877764779385336203988554483940282991166331576676821507098692768462878606447385706441101350467723086539069739204760663889697823869508940250313848272505764566539967488616070742900828027316310333462659641820166276614316308394527432421356642358032048553173698687167236502274482883905696450733210515841647042721067672739172675312810016603946217399327025535532303136650199729474470057595359475709068264649709388151552467454312979991339455977325916048277431878715535488674955264',32),
    ('integer_power_4096_0_9','integer_power','4096 64 1.23456789','716507705421739822787965919157520892470953776022352824412712413111282696947296594682464582863359325263412507663819339508142995992206379402141510201727219501640087520959999308870421986484357479062236096012530021324463066447824293737530077723958451566183193504175477507251017095313753029250072679683380891499270005412703849628364858326421128409848223614939463987378917371616848584138779098998407542852146045677168470476478536841761971752058860010535777070044963835268469167586356061117065873733210460072020166796502307961326789795821911011678787331010918302179855268697607315678440867634878003303526771453704687342690260239761610397611853062308350060429784239616203974251680453604731918864822171873380737692722742673879828445742682517699102753177989049076479524398087496549396163862840467863829965901511854038218375642386544487153865628103527498701915274696148769596847252652410236572171395892357172722034005623761561073784446730637120423032259614047603730166633262627310914286166930031088453399556692045123634577498595519822135671255835734160513586645727462386259446789823147038424655272245114721510013834762672953255911914809929768902199876091481515220954620269822596375839564918025299066363658885686920798648792876883568242422885593/996006852543976313297035895077347166614498375937827854522927745136217029544408280228449642119405325261011225428046477163302968443094056708586917960978856351800877548736295698490487661489852636637142248164993234850288695182225907083198866543144785516259010227876476005622180985202902421106784799369428662306487025238878047738978295927229176464652614072258780926993395515864428544059727096431459632436460338172803203092878568567690369352424442169799324488735379258488663117467570394199689722586663219536084700365050903672611172690595433069073856441339165450307196133467071652937150953579342217240202518152706331841491514688409085856271488032703483208295920213957021425440133255975416189837642178611680637759561810851216110243708762298068983831895255672027391692263442167368492386707572738222932608560870680348458503026067156702029889108775103946388037566135826698310292192149085829783031122567324463197117453618910709511687000601631584864089870426084310022128556465006129506168269916530695723981096052765672415208690124186754396752424691314156690169150894376608440157292649159348315735166031839791227929030298374543264781884960673314912165620468237997136977196981824366750456498352519522792437477857339890895929569058140125659136',32),
    ('integer_power_4096_0_10','integer_power','4096 65 1.23456789','442288703025629446574156501103105572924391144775724359635371426515802307181866699050657760032673840251137436893065135658880868190188343131520652865579923867853327195083458560576807577631800865465791997868013300994098686663710116705141360933601693998864990278955812727934673937857714482651185255251678707642286353561325185415283843647099331876182688324271993266314688324980679322484849989713282556769529262791752749885336700929510670674089454979506266033437896603616850781878571997581003529362908030308521592679702956859972708239350693746728022916502440487642283159790694055882848330222880313472924037896056214267887410753876692725790863237062029131743085610929115675150755733280518389544297351977468502249974092388952388958911261519407834470442070367380727887532175200325185151397120602908630684160900718724975619688024275395948339996915648322814700639820197388803637931679691504589653236472591030926903539415587722158984099357530034058169422076823482248353974887722807545912121981498129253158427016116764035164736741274435133605478025386254573089990773965376629345107939618056193837791716513422271277696926880899330609901346377372920888258692260890610168414666133056741020949319682258217489776161591126505492477536530588310359515177/498003426271988156648517947538673583307249187968913927261463872568108514772204140114224821059702662630505612714023238581651484221547028354293458980489428175900438774368147849245243830744926318318571124082496617425144347591112953541599433271572392758129505113938238002811090492601451210553392399684714331153243512619439023869489147963614588232326307036129390463496697757932214272029863548215729816218230169086401601546439284283845184676212221084899662244367689629244331558733785197099844861293331609768042350182525451836305586345297716534536928220669582725153598066733535826468575476789671108620101259076353165920745757344204542928135744016351741604147960106978510712720066627987708094918821089305840318879780905425608055121854381149034491915947627836013695846131721083684246193353786369111466304280435340174229251513033578351014944554387551973194018783067913349155146096074542914891515561283662231598558726809455354755843500300815792432044935213042155011064278232503064753084134958265347861990548026382836207604345062093377198376212345657078345084575447188304220078646324579674157867583015919895613964515149187271632390942480336657456082810234118998568488598490912183375228249176259761396218738928669945447964784529070062829568',32),
    ('integer_power_4096_1_0','integer_power','4096 -3 -1.23456789','-555031086679435709770994183567212431588540387080416776313306342163199182923706119833374997740544600513902313504696791631288775439802810933849803815564938230936967357483481031942299281627613186837452155660082534812602645295734845862014813698367446073883762907777793766140603245208758822655279772199004684124611529901807339201008216624176178232929999962175643395011851058405842499660624011605295170506566577145666395737025227802253115668164577602396789921212697824444597278390036564904801625874607754454730090792343914463409188608019662730507773834975252466289210719423885759189976128199989628195774922278580755722740547434612798317536703381537816277753943204041443651683387267113284034748961986181694370280539995180484038899937841515565986330104368567813143739277710988273571043191183950263715650019841723657764364925487112039777524309054640649477543580452572524675282642507042366269138557396921294108933350801400909206033471504135964488731018478675756019590920388492594532277024264580929336791899187416412514882763792551360598921910161057892404365165942602968559115367964126345766598693191030031622143237250331739617160335365910018369186825189191119662231414429808716306344436294058387295320008140761911243632762321104660884756982563/1044388881413152506691752710716624382579964249047383780384233483283953907971557456848826811934997558340890106714439262837987573438185793607263236087851365277945956976543709998340361590134383718314428070011855946226376318839397712745672334684344586617496807908705803704071284048740118609114467977783598029006686938976881787785946905630190260940599579453432823469303026696443059025015972399867714215541693835559885291486318237914434496734087811872639496475100189041349008417061675093668333850551032972088269550769983616369411933015213796825837188091833656751221318492846368125550225998300412344784862595674492194617023806505913245610825731835380087608622102834270197698202313169017678006675195485079921636419370285375124784014907159135459982790513399611551794271106831134090584272884279791554849782954323534517065223269061394905987693002122963395687782878948440616007412945674919823050571642377154816321380631045902916136926708342856440730447899971901781465763473223850267253059899795996090799469201774624817718449867455659250178329070473119433165550807568221846571746373296884912819520317457002440926616910874148385078411929804522981857338977648103126085903001302413467189726673216491511131602920781738033436090243804708340403154190336',32),
    ('integer_power_4096_1_1','integer_power','4096 0 -1.23456789','1',32),
    ('integer_power_4096_1_2','integer_power','4096 1 -1.23456789','-322342244416423977108662006117800837981074804805465775942296630181305311755424967378905541546504188189016149942080028313762432596450270160423615512887628666203250909640586886355740927542312730892449454737827317629162718573880620773812700215656278083321317805396559177422367389410936347401045874951215873819736072535811926881581060733973277686996359535177978531809979359810344471414856565500730054551078541398293638238074717712635349294053670244580372973481719480844842018761018055063916820422591028417860958261336637148938587670853458761540628696517050961584889523682830197730949399936220913657750079670445238882452109719443397039202221227427755526747933825866994415538121640548342027350100501338161334009902282086066415771997414999939763783280109943790079569748612119450129923660482379107377678952219293096518845420916007147385493628899678109990375301910375437523643006175142597965679398955849651447306111889302214080003139350871418151374780655810460407857179594260080529636564133688581066637276388720704188075316733878227262910461064915090080297520296823919043496163424071887598107287283755417304905771124053856828290625182399512542030815662443959718569306765646961524001272157400859525163632556836868617985845535891086969230954527/261097220353288126672938177679156095644991062261845945096058370820988476992889364212206702983749389585222526678609815709496893359546448401815809021962841319486489244135927499585090397533595929578607017502963986556594079709849428186418083671086146654374201977176450926017821012185029652278616994445899507251671734744220446946486726407547565235149894863358205867325756674110764756253993099966928553885423458889971322871579559478608624183521952968159874118775047260337252104265418773417083462637758243022067387692495904092352983253803449206459297022958414187805329623211592031387556499575103086196215648918623048654255951626478311402706432958845021902155525708567549424550578292254419501668798871269980409104842571343781196003726789783864995697628349902887948567776707783522646068221069947888712445738580883629266305817265348726496923250530740848921945719737110154001853236418729955762642910594288704080345157761475729034231677085714110182611974992975445366440868305962566813264974948999022699867300443656204429612466863914812544582267618279858291387701892055461642936593324221228204880079364250610231654227718537096269602982451130745464334744412025781521475750325603366797431668304122877782900730195434508359022560951177085100788547584',32),
    ('integer_power_4096_1_3','integer_power','4096 2 -1.23456789','397953384547048830764449153616020471986527381700845743472293912477044416179687198030294244936375012488676589409917362766461944371866831521884144509916947529538061786655560010649876866302555913898029140267329974709795219936419607100616112560445316198579243515027860676930467746749868029335216189631726434276137803427424280007027810014303240750419176029026057730481944099184607774247804784722883096906709932078369026560003221908833849517372829220607374997284352373038512028485130474492163604124627114286768641554076440704660727920385569082437227119132505954666328115136216706440980988376026387948320698006073473927654859122381726657120133544058694268093035225260242716232682048335105059703935867224996014608190299501179813319497569721929984301022542612272937137356651894737974860079382807156775344537138783495460837336536436811172627886039118625930005556787605173011390771246902767619607107985391507344536152739279748009077766941781296368450463553456736345656777633036723730703495449377589444532331706569739568786306941225734548911843175839375789592840205082079435059876701551605480312481655529756818187004505446098270864849438215831336043520407362391592999102872427493773597434924678127028167667750429397963914001373110978509409954453/261097220353288126672938177679156095644991062261845945096058370820988476992889364212206702983749389585222526678609815709496893359546448401815809021962841319486489244135927499585090397533595929578607017502963986556594079709849428186418083671086146654374201977176450926017821012185029652278616994445899507251671734744220446946486726407547565235149894863358205867325756674110764756253993099966928553885423458889971322871579559478608624183521952968159874118775047260337252104265418773417083462637758243022067387692495904092352983253803449206459297022958414187805329623211592031387556499575103086196215648918623048654255951626478311402706432958845021902155525708567549424550578292254419501668798871269980409104842571343781196003726789783864995697628349902887948567776707783522646068221069947888712445738580883629266305817265348726496923250530740848921945719737110154001853236418729955762642910594288704080345157761475729034231677085714110182611974992975445366440868305962566813264974948999022699867300443656204429612466863914812544582267618279858291387701892055461642936593324221228204880079364250610231654227718537096269602982451130745464334744412025781521475750325603366797431668304122877782900730195434508359022560951177085100788547584',32),
    ('integer_power_4096_1_4','integer_power','4096 3 -1.23456789','-982600940557217361447666157184032528594422436107275481468142337973258796638476569864545044100487366833738211760396047249910970856946019105915994224126499973565035229281969758232792023181917112456223021716703205622450494017982976985673303567502942959325595328288258494264038485636077861509671907854960762043030250653259923006091017161358443506814037531386557694678564819256583880661417380414468039329564815376070727523074272130381555918480984228431182937672197278397297367493014852536978484557872387043609633443164944598926216069069000017107527083836393013729688710302792243707182616699010848707359426361370671783669744149932120107275113492013528437429425643490425102134502050907897332974024256590566970026485349547279229280892021023461974892493050550537776211538083814302327451762497729467634072618476909154315821056402017404175439270044950278948212495863097793195515300847522837710597339869053888092527002232100637238597679158453375798125102717425970393087597253234684617455085185125384827645105583519805034572041642642818231500392051213834294949433382190700169908528006189450607883634036262157414484487555418166101988531292211608514270259874978656508645282410211500332116645888744368428633856281737336876559209633317446948395185229/522194440706576253345876355358312191289982124523691890192116741641976953985778728424413405967498779170445053357219631418993786719092896803631618043925682638972978488271854999170180795067191859157214035005927973113188159419698856372836167342172293308748403954352901852035642024370059304557233988891799014503343469488440893892973452815095130470299789726716411734651513348221529512507986199933857107770846917779942645743159118957217248367043905936319748237550094520674504208530837546834166925275516486044134775384991808184705966507606898412918594045916828375610659246423184062775112999150206172392431297837246097308511903252956622805412865917690043804311051417135098849101156584508839003337597742539960818209685142687562392007453579567729991395256699805775897135553415567045292136442139895777424891477161767258532611634530697452993846501061481697843891439474220308003706472837459911525285821188577408160690315522951458068463354171428220365223949985950890732881736611925133626529949897998045399734600887312408859224933727829625089164535236559716582775403784110923285873186648442456409760158728501220463308455437074192539205964902261490928669488824051563042951500651206733594863336608245755565801460390869016718045121902354170201577095168',32),
    ('integer_power_4096_1_5','integer_power','4096 4 -1.23456789','606543784947869631096906276549549690259090386356809452402429294205656494494951555836054480452547818221792082452702666808831444989355669325745197753266020082724620660395153809732634088434265247839985986645107227160772421514619432976560625307330790429042478023719346300519065548045263976679853930936386667014127972877583112383596122102426041566945803468752355653741289998568916065078088929873808566393768924368537597284463365228645481192598040352008781764782983052827346996344202968117619337328005047880846241571800790287731617419037304807765201807504874414085501410717669740710971110471388294287876977237283883885923846246010770582032605256672836827226121520297933176772613346595017697353184275633917429044645631053248486667068539856385545419129061128920380371385382894633188112105751801499323910162349906374182683797609904809208074624721267235518003060144669185704521841215020740739592294260875367459343592956854886991655481658774379911234187008942923249698312763047870131493490843385252866051915834536632237371491251874839063858485274419917672162679813673368143193306456803608488617057718840177583023984619511931696100752940812329478484334811802031880456486531814463209377773374372154840160557766153854760956446948536197089633591357/261097220353288126672938177679156095644991062261845945096058370820988476992889364212206702983749389585222526678609815709496893359546448401815809021962841319486489244135927499585090397533595929578607017502963986556594079709849428186418083671086146654374201977176450926017821012185029652278616994445899507251671734744220446946486726407547565235149894863358205867325756674110764756253993099966928553885423458889971322871579559478608624183521952968159874118775047260337252104265418773417083462637758243022067387692495904092352983253803449206459297022958414187805329623211592031387556499575103086196215648918623048654255951626478311402706432958845021902155525708567549424550578292254419501668798871269980409104842571343781196003726789783864995697628349902887948567776707783522646068221069947888712445738580883629266305817265348726496923250530740848921945719737110154001853236418729955762642910594288704080345157761475729034231677085714110182611974992975445366440868305962566813264974948999022699867300443656204429612466863914812544582267618279858291387701892055461642936593324221228204880079364250610231654227718537096269602982451130745464334744412025781521475750325603366797431668304122877782900730195434508359022560951177085100788547584',32),
    ('integer_power_4096_1_6','integer_power','4096 7 -1.23456789','-142664888573996090982756643053851280506618879179794118774860776645127936527475053506427399668614508751468258210418091468042491927396307978856066352645500615237782927633538531510183159049240628504946869997610895927150592032662333880441220933673023137231441691382719123438126850511808728716849669109214374928087938102306405951354996957515949158588606397022458416327815963734297036715729580574361339408273880216325786232998031371250241914569186489219069971189298938286587169503394194402899500450340942406848906900876764968761795671874058678601942184257007923022191939507052672856437863475716751088179435788268515745586752906010128163038330563533795275918540764488742114415825599338071457719608780367251738842173496618651431379002573616187665143479163613423553110735671498575713665823306822742517308609170250737047582367560926970369361997463093194610457597896474382307368401827450329355794938802091847879154295742786489641402886998046024364315812746089370731933870031978341929468854439906801142040202946760861301426332937701552775912673934189661728274652288981690769858065648208926334658495488914060715552322204811462206049696778580277901590184275593671145347361245277578434901266243466119606777637327339016745754581121280550724511055829/32637152544161015834117272209894511955623882782730743137007296352623559624111170526525837872968673698152815834826226963687111669943306050226976127745355164935811155516990937448136299691699491197325877187870498319574259963731178523302260458885768331796775247147056365752227626523128706534827124305737438406458966843027555868310840800943445654393736857919775733415719584263845594531749137495866069235677932361246415358947444934826078022940244121019984264846880907542156513033177346677135432829719780377758423461561988011544122906725431150807412127869801773475666202901449003923444562446887885774526956114827881081781993953309788925338304119855627737769440713570943678068822286531802437708599858908747551138105321417972649500465848722983124462203543737860993570972088472940330758527633743486089055717322610453658288227158168590812115406316342606115243214967138769250231654552341244470330363824286088010043144720184466129278959635714263772826496874121930670805108538245320851658121868624877837483412555457025553701558357989351568072783452284982286423462736506932705367074165527653525610009920531326278956778464817137033700372806391343183041843051503222690184468790700420849678958538015359722862591274429313544877820118897135637598568448',32),
    ('integer_power_4096_1_7','integer_power','4096 16 -1.23456789','950499507243844018255363864638667851563588361251300078584595397382741645914513946922392589011864736614499047321657461751298686696898834110871281197995552607003827934565701268598685157495167220352405815324271681973623256137504799768193495995207116766367956347328963860722237801041602158881489970657781024216293274338761518875220680300630424962424095440786919087683302472038699120531612407152339668828351892724156994806097387450609076149465047178176755330654822587677111278200287888588375027480061297815183765791779048084473963173260916019643063660179167128362957088635770235767574995491781144674143774363896725301202730070953830982990922320868536972160988762919976107292656320161761685284450640934313845134131446046707228501020564241427257765779045491220861725505516550005182313812455427122564975431699156946620773491095226946744125555839180040597466419997058651067409718034282065625081116927484376617523173511037340957621450297844363874418746025073937054099376907963432234859447026542651053788218393030397311119207149076366092475521175551885264887903775242303885852693603535014334596599745644867853451534527231128739323269944938020868347531429007435466794315574508977937013079829308239376155196467984472924443514345920101812737137857/32637152544161015834117272209894511955623882782730743137007296352623559624111170526525837872968673698152815834826226963687111669943306050226976127745355164935811155516990937448136299691699491197325877187870498319574259963731178523302260458885768331796775247147056365752227626523128706534827124305737438406458966843027555868310840800943445654393736857919775733415719584263845594531749137495866069235677932361246415358947444934826078022940244121019984264846880907542156513033177346677135432829719780377758423461561988011544122906725431150807412127869801773475666202901449003923444562446887885774526956114827881081781993953309788925338304119855627737769440713570943678068822286531802437708599858908747551138105321417972649500465848722983124462203543737860993570972088472940330758527633743486089055717322610453658288227158168590812115406316342606115243214967138769250231654552341244470330363824286088010043144720184466129278959635714263772826496874121930670805108538245320851658121868624877837483412555457025553701558357989351568072783452284982286423462736506932705367074165527653525610009920531326278956778464817137033700372806391343183041843051503222690184468790700420849678958538015359722862591274429313544877820118897135637598568448',32),
    ('integer_power_4096_1_8','integer_power','4096 31 -1.23456789','-700691058122412942826582501856504215937522938358994896101269851392906584662034103191416845726081532774089382502204401635494413467076696326861073147858144832895797510158737507305716137918561110224151365345177644262228086312492143600310194796500320488545075965291138013146460386032254460828046985300195474131764405812370645209670512463830033890242099724327037448691882286986439596835721294011380823619108806760112535429162908083810419883273942319815988076517807751660175315161070228986025005784986280561907797306593834753188734668594382049329310978859579414518871547536521924745375075230316620155596407042279359678391585032942081031775855296117142644057811362538572770445246459579686240221971205932349841303610994714894557345767706531820493916198509309461935547186682672859132069823337862215085667866954153558807219711384505448727565153322442437046564837735005500519634904205397017141414440159425493080586077947194553756923763004530535886585535175860771928768254073775292665337862319534500428894552093202238822629254799511632253184803642052181798393575094575193716629945668156257215793069903325532604914317239630748108897093173327253988511969131667265964370857272602334181660147008149268217463823251599286749844572984808906783300985093/1019911017005031744816164756559203498613246336960335723031478011019486238253474078953932433530271053067275494838319592615222239685728314069593003992042348904244098609905966795254259365365609099916433662120953072486695623866599328853195639340180260368649226473345511429757113328847772079213347634554294950201842713844611120884713775029482676699804276809992991669241237008245174829117160546745814663614935386288950479967107654213314938216882628781874508276465028360692391032286792083660482275928743136804950733173812125360753840835169723462731628995931305421114568840670281372607642576465246430453967378588371283805687311040930903916822003745488366805295022299091989939650696454118826178393745590898360973065791294311645296889557772593222639443860741808156049092877764779385336203988554483940282991166331576676821507098692768462878606447385706441101350467723086539069739204760663889697823869508940250313848272505764566539967488616070742900828027316310333462659641820166276614316308394527432421356642358032048553173698687167236502274482883905696450733210515841647042721067672739172675312810016603946217399327025535532303136650199729474470057595359475709068264649709388151552467454312979991339455977325916048277431878715535488674955264',32),
    ('integer_power_4096_1_9','integer_power','4096 64 -1.23456789','716507705421739822787965919157520892470953776022352824412712413111282696947296594682464582863359325263412507663819339508142995992206379402141510201727219501640087520959999308870421986484357479062236096012530021324463066447824293737530077723958451566183193504175477507251017095313753029250072679683380891499270005412703849628364858326421128409848223614939463987378917371616848584138779098998407542852146045677168470476478536841761971752058860010535777070044963835268469167586356061117065873733210460072020166796502307961326789795821911011678787331010918302179855268697607315678440867634878003303526771453704687342690260239761610397611853062308350060429784239616203974251680453604731918864822171873380737692722742673879828445742682517699102753177989049076479524398087496549396163862840467863829965901511854038218375642386544487153865628103527498701915274696148769596847252652410236572171395892357172722034005623761561073784446730637120423032259614047603730166633262627310914286166930031088453399556692045123634577498595519822135671255835734160513586645727462386259446789823147038424655272245114721510013834762672953255911914809929768902199876091481515220954620269822596375839564918025299066363658885686920798648792876883568242422885593/996006852543976313297035895077347166614498375937827854522927745136217029544408280228449642119405325261011225428046477163302968443094056708586917960978856351800877548736295698490487661489852636637142248164993234850288695182225907083198866543144785516259010227876476005622180985202902421106784799369428662306487025238878047738978295927229176464652614072258780926993395515864428544059727096431459632436460338172803203092878568567690369352424442169799324488735379258488663117467570394199689722586663219536084700365050903672611172690595433069073856441339165450307196133467071652937150953579342217240202518152706331841491514688409085856271488032703483208295920213957021425440133255975416189837642178611680637759561810851216110243708762298068983831895255672027391692263442167368492386707572738222932608560870680348458503026067156702029889108775103946388037566135826698310292192149085829783031122567324463197117453618910709511687000601631584864089870426084310022128556465006129506168269916530695723981096052765672415208690124186754396752424691314156690169150894376608440157292649159348315735166031839791227929030298374543264781884960673314912165620468237997136977196981824366750456498352519522792437477857339890895929569058140125659136',32),
    ('integer_power_4096_1_10','integer_power','4096 65 -1.23456789','-442288703025629446574156501103105572924391144775724359635371426515802307181866699050657760032673840251137436893065135658880868190188343131520652865579923867853327195083458560576807577631800865465791997868013300994098686663710116705141360933601693998864990278955812727934673937857714482651185255251678707642286353561325185415283843647099331876182688324271993266314688324980679322484849989713282556769529262791752749885336700929510670674089454979506266033437896603616850781878571997581003529362908030308521592679702956859972708239350693746728022916502440487642283159790694055882848330222880313472924037896056214267887410753876692725790863237062029131743085610929115675150755733280518389544297351977468502249974092388952388958911261519407834470442070367380727887532175200325185151397120602908630684160900718724975619688024275395948339996915648322814700639820197388803637931679691504589653236472591030926903539415587722158984099357530034058169422076823482248353974887722807545912121981498129253158427016116764035164736741274435133605478025386254573089990773965376629345107939618056193837791716513422271277696926880899330609901346377372920888258692260890610168414666133056741020949319682258217489776161591126505492477536530588310359515177/498003426271988156648517947538673583307249187968913927261463872568108514772204140114224821059702662630505612714023238581651484221547028354293458980489428175900438774368147849245243830744926318318571124082496617425144347591112953541599433271572392758129505113938238002811090492601451210553392399684714331153243512619439023869489147963614588232326307036129390463496697757932214272029863548215729816218230169086401601546439284283845184676212221084899662244367689629244331558733785197099844861293331609768042350182525451836305586345297716534536928220669582725153598066733535826468575476789671108620101259076353165920745757344204542928135744016351741604147960106978510712720066627987708094918821089305840318879780905425608055121854381149034491915947627836013695846131721083684246193353786369111466304280435340174229251513033578351014944554387551973194018783067913349155146096074542914891515561283662231598558726809455354755843500300815792432044935213042155011064278232503064753084134958265347861990548026382836207604345062093377198376212345657078345084575447188304220078646324579674157867583015919895613964515149187271632390942480336657456082810234118998568488598490912183375228249176259761396218738928669945447964784529070062829568',32),
    ('integer_power_4096_2_0','integer_power','4096 -3 1.5','618897114911497781743260865609851485973312147583634832820286508612713426946108122577082555220739293831638581756704748348437080555961951767267102866874883127671678208322198517535029090450005166408549967414433153319334114867791237182620642775907903180738849131084920713523723880734885101697462505353243276448407074949263281650931499632705339816651602639071302796624015820114405348157613273995682498098781532183635728288188585430775998064644629257860442355614926839317930913814325981433086726252463983459715289345175476367058923268274842563459074424790315111834855403168218148474207998992836945057696352992291670884162255707207849250859692939484496360664949827715672710045815211269735115066782509676990599359626835777851723860685723932124434246230162732771433642137381412794420309857350987588059130639599131565668280455740085870214929186443237567814982446784261105782170634474026561807746158445721372634892225804979505858919530869840853766191348131497351979711687836355713927739199879108794547833601051629521610933254788538814920491301021107812246252330410798131301775628620376244633789817752297742771328539777273117083503365810087692952497171939616667310164741512541313890208398943106080670579508611400316110275700032419757275943223903/2088777762826305013383505421433248765159928498094767560768466966567907815943114913697653623869995116681780213428878525675975146876371587214526472175702730555891913953087419996680723180268767436628856140023711892452752637678795425491344669368689173234993615817411607408142568097480237218228935955567196058013373877953763575571893811260380521881199158906865646938606053392886118050031944799735428431083387671119770582972636475828868993468175623745278992950200378082698016834123350187336667701102065944176539101539967232738823866030427593651674376183667313502442636985692736251100451996600824689569725191348984389234047613011826491221651463670760175217244205668540395396404626338035356013350390970159843272838740570750249568029814318270919965581026799223103588542213662268181168545768559583109699565908647069034130446538122789811975386004245926791375565757896881232014825891349839646101143284754309632642761262091805832273853416685712881460895799943803562931526946447700534506119799591992181598938403549249635436899734911318500356658140946238866331101615136443693143492746593769825639040634914004881853233821748296770156823859609045963714677955296206252171806002604826934379453346432983022263205841563476066872180487609416680806308380672',32),
    ('integer_power_4096_2_1','integer_power','4096 0 1.5','1',32),
    ('integer_power_4096_2_2','integer_power','4096 1 1.5','3/2',32),
    ('integer_power_4096_2_3','integer_power','4096 2 1.5','9/4',32),
    ('integer_power_4096_2_4','integer_power','4096 3 1.5','27/8',32),
    ('integer_power_4096_2_5','integer_power','4096 4 1.5','81/16',32),
    ('integer_power_4096_2_6','integer_power','4096 7 1.5','2187/128',32),
    ('integer_power_4096_2_7','integer_power','4096 16 1.5','43046721/65536',32),
    ('integer_power_4096_2_8','integer_power','4096 31 1.5','617673396283947/2147483648',32),
    ('integer_power_4096_2_9','integer_power','4096 64 1.5','3433683820292512484657849089281/18446744073709551616',32),
    ('integer_power_4096_2_10','integer_power','4096 65 1.5','10301051460877537453973547267843/36893488147419103232',32),
    ('integer_power_4096_3_0','integer_power','4096 -3 -0.5','-8',32),
    ('integer_power_4096_3_1','integer_power','4096 0 -0.5','1',32),
    ('integer_power_4096_3_2','integer_power','4096 1 -0.5','-1/2',32),
    ('integer_power_4096_3_3','integer_power','4096 2 -0.5','1/4',32),
    ('integer_power_4096_3_4','integer_power','4096 3 -0.5','-1/8',32),
    ('integer_power_4096_3_5','integer_power','4096 4 -0.5','1/16',32),
    ('integer_power_4096_3_6','integer_power','4096 7 -0.5','-1/128',32),
    ('integer_power_4096_3_7','integer_power','4096 16 -0.5','1/65536',32),
    ('integer_power_4096_3_8','integer_power','4096 31 -0.5','-1/2147483648',32),
    ('integer_power_4096_3_9','integer_power','4096 64 -0.5','1/18446744073709551616',32),
    ('integer_power_4096_3_10','integer_power','4096 65 -0.5','-1/36893488147419103232',32),
    ('integer_power_4096_4_0','integer_power','4096 -3 0.0','inf',32),
    ('integer_power_4096_4_1','integer_power','4096 0 0.0','1',32),
    ('integer_power_4096_4_2','integer_power','4096 1 0.0','0.0',32),
    ('integer_power_4096_4_3','integer_power','4096 2 0.0','0.0',32),
    ('integer_power_4096_4_4','integer_power','4096 3 0.0','0.0',32),
    ('integer_power_4096_4_5','integer_power','4096 4 0.0','0.0',32),
    ('integer_power_4096_4_6','integer_power','4096 7 0.0','0.0',32),
    ('integer_power_4096_4_7','integer_power','4096 16 0.0','0.0',32),
    ('integer_power_4096_4_8','integer_power','4096 31 0.0','0.0',32),
    ('integer_power_4096_4_9','integer_power','4096 64 0.0','0.0',32),
    ('integer_power_4096_4_10','integer_power','4096 65 0.0','0.0',32),
    ('integer_power_4096_5_0','integer_power','4096 -3 -0.0','-inf',32),
    ('integer_power_4096_5_1','integer_power','4096 0 -0.0','1',32),
    ('integer_power_4096_5_2','integer_power','4096 1 -0.0','-0.0',32),
    ('integer_power_4096_5_3','integer_power','4096 2 -0.0','0.0',32),
    ('integer_power_4096_5_4','integer_power','4096 3 -0.0','-0.0',32),
    ('integer_power_4096_5_5','integer_power','4096 4 -0.0','0.0',32),
    ('integer_power_4096_5_6','integer_power','4096 7 -0.0','-0.0',32),
    ('integer_power_4096_5_7','integer_power','4096 16 -0.0','0.0',32),
    ('integer_power_4096_5_8','integer_power','4096 31 -0.0','-0.0',32),
    ('integer_power_4096_5_9','integer_power','4096 64 -0.0','0.0',32),
    ('integer_power_4096_5_10','integer_power','4096 65 -0.0','-0.0',32)

ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,
    expected=excluded.expected,precision=excluded.precision;
