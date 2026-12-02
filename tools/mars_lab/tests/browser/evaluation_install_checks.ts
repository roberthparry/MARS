/**
 * @file evaluation_install_checks.ts
 * @brief Native result-installation ordering and completion regressions.
 *
 * Checks service plans across worksheet modes and deferred browser effects, preserving opaque result metadata and ownership boundaries.
 */

/** Ordered native installer plans and browser completion boundaries; run after Lab readiness. */
window.checkLabEvaluationInstall = async function checkLabEvaluationInstall() {
    function check(condition: unknown, message: string): void {
        if (!condition)
            throw new Error('Evaluation install: ' + message);
    }
    function equal(actual: unknown, expected: unknown, message: string): void {
        check(Object.is(actual, expected), message);
    }
    function names(plan: EvaluationInstallFixturePlan): string {
        return plan.calls.map(call => call.service).join(',');
    }
    function service(plan: EvaluationInstallFixturePlan, name: string): EvaluationInstallFixtureCall {
        return plan.calls.find(call => call.service === name)!;
    }
    const modes = ['expression', 'equation', 'diffequation', 'matrix', 'integrator', 'datetime', 'almanac'] as const;
    for (let mode = 0; mode < modes.length; ++mode) {
        const frame = {mode, request: {token: 17}, current: false};
        const step = () => labDOM.call<EvaluationFixturePlan>('lab_flow_step', 5, frame, {});
        const scheduled = step();
        equal(scheduled.calls[0].service, 'yieldToDrawing', `${modes[mode]} installation yields to drawing`);
        equal(scheduled.wait, true, 'installation waits for a browser turn, not merely a promise microtask');
        equal(step().calls[0].service, 'requestCurrent', 'ownership is checked after the drawing opportunity');
        equal(step().done, true, 'superseded results finish without creating cards or mutating the DOM');
    }
    const bindings = Object.freeze([
        Object.freeze({name: ' x ', value: 'π/7'}), Object.freeze({name: 'c', kind: 'constant', value: '?'}),
        Object.freeze({name: '__proto__', value: 'opaque native value'})
    ]);
    const data = Object.freeze({expression: 'native expression', binding_values: bindings, evaluation_ready: false});
    const context = Object.freeze({text: 'authored source', editorText: 'authored source', editorBodyText: 'body'});
    const calendar: {readonly text: string}[] = [];
    for (let index = 0; index < 4; ++index)
        calendar.push(Object.freeze({text: 'calendar ' + index}));
    const cards = Object.freeze({
        expression: 'expression card',
        function: 'function card',
        value: 'value card',
        derivative: 'native derivative',
        differentiable: true,
        expandable: true,
        scalar: 'native scalar',
        calendar: Object.freeze(calendar)
    });
    let fullText = 'before editor', expressionText = 'before matrix', fullReads = 0, expressionReads = 0;
    const view = Object.freeze({
        editors: new Map(),
        get fullText() {
            ++fullReads;
            return fullText;
        },
        get expressionText() {
            ++expressionReads;
            return expressionText;
        }
    });
    function plan(mode: number, phase: number, response: unknown = data, captured: unknown = context,
                  outcome = 2): EvaluationInstallFixturePlan {
        return labDOM.call<EvaluationInstallFixturePlan>(
            'lab_evaluation_install', mode, phase, outcome, response, captured, cards, view);
    }
    const expected = [
        [
            'setRenderedResult,setExpressionEditor',
            'installEvaluationTextCards,present,source,saveWorksheetState,derivative,variables'
        ],
        ['render,installEvaluationTextCards,renderVariableValues', 'setValueCardVisible,modeSource,saveWorksheetState,variables'],
        [
            'render,scheduleRenderedTeXFit,solverTextCards,present,clearVariableValues',
            'setValueText,setValueCardVisible,modeSource,saveWorksheetState,variables'
        ],
        ['displayMatrixResult,scalar,present,setExpressionEditor', 'modeSource,saveWorksheetState,variables'],
        [
            'render,installEvaluationTextCards,applyIntegratorBindingState,applyIntegratorResultBound',
            'saveWorksheetState,variables'
        ],
        [
            'calendarCard,calendarCard,calendarCard,calendarCard,present,setDatetimeLocalText,' +
                'applyCalendarEvaluationFields,setResultInputText',
            'clearVariableValues,variables,saveLastDatetimeState'
        ],
        [
            'almanacRender,almanacAccept,refreshAlmanacLandTotality,present,installEvaluationTextCards,' +
                'applyCalendarEvaluationFields',
            'clearVariableValues,variables,saveLastAlmanacState'
        ]
    ];
    const beforeDOM = WorksheetContext.rendered.innerHTML, beforeEditor = WorksheetContext.expr.value;
    const odeSource = '{ m*Dtt(x)+c*Dt(x)+k*x=0 | t=?; m=?,c=?,k=?; m>0; c>=0; k>0 }';
    const odePlan = plan(2, 0, {binding_expression: odeSource, binding_values: bindings});
    equal(service(odePlan, 'setExpressionEditor').args[0], odeSource, 'ODE editor retains native parameter envelope');
    equal(service(odePlan, 'setExpressionEditor').args[1], bindings, 'ODE parameters reach editable numeric controls');
    check(!names(plan(2, 1)).includes('clearVariableValues'), 'ODE completion retains its parameter inputs');
    for (let mode = 0; mode < modes.length; ++mode) {
        for (let phase = 0; phase < 2; ++phase)
            equal(names(plan(mode, phase)), expected[mode][phase], modes[mode] + ' phase ' + phase + ' service order');
    }
    equal(WorksheetContext.rendered.innerHTML, beforeDOM, 'creating plans cannot project result DOM');
    equal(WorksheetContext.expr.value, beforeEditor, 'creating plans cannot project editor DOM');
    equal(bindings[0].value, 'π/7', 'frozen native bindings remain untouched');
    equal(view.fullText, 'before editor', 'live view property was not overwritten');
    check(
        typeof Object.getOwnPropertyDescriptor(view, 'fullText')!.get === 'function', 'live getter remains an accessor');
    equal(service(plan(0, 0), 'setRenderedResult').args[0], data, 'native payload identity retained');
    equal(service(plan(0, 0), 'setExpressionEditor').args[3], false, 'false readiness is not defaulted');
    equal(service(plan(0, 1), 'installEvaluationTextCards').args[0], cards, 'card record identity retained');
    equal((service(plan(0, 1), 'variables').args[0] as string[]).join(','), 'x,__proto__', 'constants excluded without special keys');
    equal(service(plan(1, 0), 'render').args[2], true, 'equation expansion is retained');
    for (const mode of [1, 2]) {
        equal((service(plan(mode, 1), 'variables').args[0] as string[]).join(','), 'x,__proto__', 'solver axes retain native metadata');
        equal(service(plan(mode, 1), 'variables').args[1], false, 'solver plots do not enable expression calculus');
    }
    equal(service(plan(2, 1), 'setValueCardVisible').args[0], true, 'solver value card is explicitly visible');
    equal(service(plan(1, 1), 'setValueCardVisible').args[0], true, 'equation solutions are restored after plotting');
    equal(plan(5, 0).calls[3].args[0], cards.calendar[3], 'calendar card records retain identity');

    const authored = {name: 'x', value: 'authored π/5', display: 'authored display'};
    const visible = {name: 'x', value: 'visible α + β', display: 'visible display'};
    const editorView = {editors: new Map([[context.text, {bindings: [authored]}]])};
    function overlay(captured: object): WorksheetBinding[] {
        const result = labDOM.call<EvaluationInstallFixturePlan>(
            'lab_evaluation_install', 0, 0, 2, data, captured, cards, editorView);
        return service(result, 'setExpressionEditor').args[1] as WorksheetBinding[];
    }
    equal(overlay(context)[0].value, authored.value, 'cached authored value overrides native discovery value');
    const visibleOverlay = overlay({...context, enteredBindings: [visible]});
    equal(visibleOverlay[0].value, visible.value, 'visible authored value has final precedence');
    equal(visibleOverlay[0].display, visible.display, 'visible display follows the same exact-name overlay');
    equal(visibleOverlay[0].name, bindings[0].name, 'overlay retains native binding identity text');
    equal(visibleOverlay[1], bindings[1], 'unmatched binding record retains identity');

    equal(names(plan(0, 0, data, context, 3)), 'renderVariableValues', 'partial result preserves editor and rendering');
    const partial = plan(0, 1, data, context, 3);
    equal(
        names(partial), 'installEvaluationTextCards,present,source,derivative,variables', 'partial result skips save');
    equal(service(partial, 'source').args[1], context.text, 'partial result still retains evaluated source');
    for (const mode of [-1, 7, 2147483647]) equal(plan(mode, 0), null, 'invalid mode is inert');
    for (const phase of [-1, 2]) equal(plan(0, phase), null, 'invalid phase is inert');
    for (const outcome of [0, 1, 4]) equal(plan(0, 0, data, context, outcome), null, 'unaccepted outcome is inert');
    for (let mode = 1; mode < 7; ++mode) equal(plan(mode, 0, data, context, 3), null, 'partial is Expression-only');

    for (const values of [undefined, null, false, '', {}, {0: bindings[0], length: 1}, [], bindings]) {
        const response = Object.freeze({binding_values: values});
        equal(
            names(plan(0, 0, response, context, 3)), values ? 'renderVariableValues' : '',
            'partial Expression uses truthiness, not an array check');
        equal(
            plan(1, 0, response).calls.at(-1)!.service,
            Array.isArray(values) ? 'renderVariableValues' : 'clearVariableValues',
            'Equation accepts an explicit empty array');
        equal(
            plan(3, 0, response).calls.at(-1)!.service,
            Array.isArray(values) && values.length ? 'setExpressionEditor' : 'clearVariableValues',
            'Matrix requires a non-empty actual array');
    }
    const matrixSource = '{ (1,2;3,4)^x | ; x = ? }', matrixBody = '(1,2;3,4)^x';
    view.editors.set(matrixSource, {body: matrixBody});
    const matrixEditor = service(plan(3, 0, data, {text: matrixSource}), 'setExpressionEditor');
    equal(matrixEditor.args[0], matrixSource, 'matrix result installation retains authored binding declarations');
    equal(matrixEditor.args[2], matrixBody, 'matrix editor displays its body while retaining the full source');
    view.editors.delete(matrixSource);
    fullReads = expressionReads = 0;
    plan(0, 0);
    plan(3, 0);
    equal(fullReads + expressionReads, 0, 'phase zero cannot read post-editor state');
    fullText = 'new full editor source';
    expressionText = 'new matrix editor source';
    equal(
        service(plan(0, 1, data, {text: context.text}), 'saveWorksheetState').args[1], fullText,
        'expression completion reads current full text');
    equal(fullReads, 1, 'expression completion reads full text once');
    plan(0, 1);
    equal(fullReads, 1, 'authored editor text short-circuits fallback getter');
    equal(service(plan(3, 1), 'modeSource').args[1], expressionText, 'matrix completion reads current editor text');
    equal(expressionReads, 1, 'matrix completion reads editor text once');

    const largeEntries: WorksheetBinding[] = [];
    for (let index = 0; index < 1600; ++index)
        largeEntries.push(Object.freeze({name: 'p' + index, value: '?'}));
    const large = Object.freeze(largeEntries);
    const largeResponse = Object.freeze({expression: 'native', binding_values: large});
    const selected = service(plan(0, 0, largeResponse), 'setExpressionEditor').args[1] as WorksheetBinding[];
    const variables = service(plan(0, 1, largeResponse), 'variables').args[0] as string[];
    equal(selected.length, 1600, 'large binding overlay releases temporary handles');
    equal(variables.length, 1600, 'large variable selection releases temporary handles');
    plan(6, 0);
    equal(selected[1599], large[1599], 'returned bindings survive subsequent handle-table reuse');
    equal(variables[1599], 'p1599', 'returned variable names are browser values, not handles');
    const sentinel = new Error('installer service fixture');
    const executed: string[] = [];
    let thrown;
    try {
        labDOM.services(plan(6, 0), {
            almanacRender() {
                executed.push('render');
                throw sentinel;
            },
            almanacAccept: () => executed.push('accept')
        });
    } catch (error) {
        thrown = error;
    }
    equal(thrown, sentinel, 'service exception propagates unchanged');
    equal(executed.join(','), 'render', 'service failure prevents later effects');

    // Real installer adapters, with browser effects observed rather than committed to the active worksheet.
    const modeText: {[mode: string]: string} = {};
    for (const mode of modes)
        modeText[mode] = WorksheetContext.modeEditorText[mode];
    const saved = {
        call: labDOM.call,
        fetch: window.fetch,
        mode: WorksheetWorkspace.mode.currentMode(),
        fullText: WorksheetContext.labEditorState.fullText,
        displayText: WorksheetContext.labEditorState.displayText,
        editorBody: WorksheetContext.expr.value,
        lastInput: WorksheetContext.labEditorState.lastInput,
        lastTex: WorksheetWorkspace.presentation.state.lastTex,
        lastDerivativeExpression: WorksheetWorkspace.presentation.state.lastDerivativeExpression,
        lastMatrixScalarExpression: WorksheetWorkspace.presentation.state.lastMatrixScalarExpression,
        currentVariables: WorksheetBindings.panel.currentVariables,
        currentDifferentiable: WorksheetBindings.panel.currentDifferentiable,
        almanacLastWorksheetData: WorksheetContext.worksheetSession.calendar.almanacLastWorksheetData,
        modeText
    };
    const originals = new Map<string, unknown>();
    const originalCalendarSave = WorksheetPersistence.persistence.saveCalendar;
    const events: {name: string; args: unknown[]}[] = [];
    function replace(name: string, callback: (...args: never[]) => unknown): void {
        if (!originals.has(name))
            originals.set(name, Reflect.get(labTestModuleOwner(name), name));
        Reflect.set(labTestModuleOwner(name), name, callback);
    }
    function record(name: string): (...args: unknown[]) => number {
        return function recordCall(...args: unknown[]): number {
            return events.push({name, args});
        };
    }
    function calls(name: string): {name: string; args: unknown[]}[] {
        return events.filter(event => event.name === name);
    }
    let mode = 'expression', liveText = 'old live text';
    const requests: (WorksheetRequests.MarsApiRequest | null)[] = [];
    const pending: {task: Promise<unknown>; gate: LabTestResponseGate}[] = [];
    try {
        function recordSave(calendarMode: WorksheetMode): void {
            events.push({name: calendarMode === 'datetime' ? 'saveLastDatetimeState' : 'saveLastAlmanacState', args: []});
        }
        Reflect.set(WorksheetPersistence.persistence, 'saveCalendar', recordSave);
        for (const name
                 of ['setRenderedResult', 'setExpressionEditor', 'renderVariableValues', 'clearVariableValues',
                     'setExpandableText', 'setResultInputText', 'setValueText', 'setValueCardVisible',
                     'renderDerivativeButtons', 'saveWorksheetState', 'displayMatrixResult', 'scheduleRenderedTeXFit',
                     'scheduleSolverTexFit', 'applyIntegratorBindingState', 'applyIntegratorResultBound',
                     'renderDatetimeSections', 'setDatetimeLocalText', 'applyCalendarEvaluationFields',
                     'renderAlmanacWorksheet',
                     'refreshAlmanacLandTotality', 'setBusy', 'setActionRunning'])
            replace(name, record(name));
        replace('currentMode', () => mode);
        WorksheetContext.expr.value = liveText;
        WorksheetContext.labEditorState.displayText = '';
        // Preserve the production bridge's generic result contract at this fixture boundary.
        labDOM.call = function callFixture<T = unknown>(name: string, ...args: unknown[]): T {
            if (['lab_evaluation_render', 'lab_evaluation_cards_present', 'lab_evaluation_solver'].includes(name)) {
                events.push({name, args});
                return (name === 'lab_evaluation_render' ? 'native TeX' : undefined) as T;
            }
            return saved.call<T>(name, ...args);
        };
        function installEditor(...args: unknown[]): void {
            events.push({name: 'setExpressionEditor', args});
            WorksheetContext.labEditorState.fullText = 'installed full text';
            liveText = 'installed matrix text';
            WorksheetContext.expr.value = liveText;
            WorksheetContext.labEditorState.displayText = '';
        }
        replace('setExpressionEditor', installEditor);
        await WorksheetRequests.evaluation.installEvaluationResult(0, data, {text: 'authored source'}, 2);
        equal(calls('saveWorksheetState')[0].args[1], 'installed full text', 'real wrapper defers full-text getter');
        equal(WorksheetContext.labEditorState.lastInput, 'authored source', 'source setter updates native owner');
        mode = 'matrix';
        events.length = 0;
        await WorksheetRequests.evaluation.installEvaluationResult(3, data, context, 2);
        equal(WorksheetContext.modeEditorText.matrix, 'installed matrix text', 'real wrapper defers matrix getter');
        equal(calls('saveWorksheetState')[0].args.length, 1, 'matrix save retains execution-time default argument');
        check(
            typeof Object.getOwnPropertyDescriptor(WorksheetContext.modeEditorText, 'matrix')!.set === 'function',
            'real wrapper preserves the native workspace accessor');

        mode = 'almanac';
        WorksheetRequests.labRequests.modeChanged(mode);
        events.length = 0;
        let painted = false, frameDelayed = false;
        const paintingFrame = requestAnimationFrame(() => { painted = true; });
        // The installer also yields through a bounded timer when the browser suspends frame callbacks.
        const paintingTimeout = window.setTimeout(() => { frameDelayed = true; }, 100);
        replace('renderAlmanacWorksheet', (...args: unknown[]) => {
            check(painted || document.hidden || frameDelayed,
                  'result installation follows a drawing opportunity or its bounded fallback');
            events.push({name: 'renderAlmanacWorksheet', args});
        });
        const drawingRequest = WorksheetRequests.labRequests.begin('evaluate', mode);
        requests.push(drawingRequest);
        const drawingTask = WorksheetRequests.evaluation.installEvaluationResult(6, data, context, 2, drawingRequest);
        equal(calls('renderAlmanacWorksheet').length, 0, 'a ready result does not render synchronously');
        try { await drawingTask; }
        finally {
            cancelAnimationFrame(paintingFrame);
            clearTimeout(paintingTimeout);
        }
        equal(calls('renderAlmanacWorksheet').length, 1, 'current result installs once after drawing');
        WorksheetRequests.labRequests.finish(drawingRequest);

        const staleRequest = WorksheetRequests.labRequests.begin('evaluate', mode);
        requests.push(staleRequest);
        events.length = 0;
        const staleTask = WorksheetRequests.evaluation.installEvaluationResult(6, data, context, 2, staleRequest);
        const newerRequest = WorksheetRequests.labRequests.begin('evaluate', mode);
        requests.push(newerRequest);
        await staleTask;
        equal(calls('renderAlmanacWorksheet').length + calls('saveLastAlmanacState').length, 0,
              'a selection superseded during the drawing yield cannot render or persist');
        WorksheetRequests.labRequests.finish(newerRequest);
        WorksheetRequests.labRequests.finish(staleRequest);
        events.length = 0;
        const previousAlmanac = WorksheetContext.worksheetSession.calendar.almanacLastWorksheetData;
        function failRender(): never {
            throw sentinel;
        }
        replace('renderAlmanacWorksheet', failRender);
        thrown = null;
        try {
            await WorksheetRequests.evaluation.installEvaluationResult(6, data, context, 2);
        } catch (error) {
            thrown = error;
        }
        equal(thrown, sentinel, 'real wrapper propagates presentation failure');
        equal(WorksheetContext.worksheetSession.calendar.almanacLastWorksheetData, previousAlmanac, 'failed render cannot replace saved Almanac');
        equal(
            calls('refreshAlmanacLandTotality').length + calls('saveLastAlmanacState').length, 0,
            'failed first phase cannot start background work or persistence');

        mode = 'diffequation';
        WorksheetRequests.labRequests.modeChanged(mode);
        function response(payload: unknown): Response {
            return new Response(labWire.encode(payload), {headers: {'Content-Type': 'application/x-protobuf'}});
        }
        function failEarlyCompletion(): never {
            throw new Error('Evaluation install: solver installer completed without requesting a render');
        }
        for (const scenario of ['failure', 'no SVG', 'SVG', 'stale success', 'stale failure']) {
            const gate = LabTestBrowser.responseGate();
            const entered = LabTestBrowser.signal();
            const request = WorksheetRequests.labRequests.begin('evaluate', mode);
            requests.push(request);
            check(request, 'solver fixture owns a main request');
            events.length = 0;
            window.fetch = function awaitResponse(url, options) {
                entered.resolve();
                equal(String(url), '/render_TeX', 'solver request uses the native renderer');
                equal((labWire.decode(options!.body as Uint8Array<ArrayBuffer>) as {tex: string}).tex, 'native solver source', 'opaque solver source is unchanged');
                return gate.promise;
            };
            const payload = {
                ok: true,
                status: 'solved',
                steps: 'plain derivation',
                steps_left_TeX: 'native solver source',
                solutions: 'native roots'
            };
            const task = WorksheetRequests.evaluation.installEvaluationResult(2, payload, context, 2, request);
            pending.push({task, gate});
            await Promise.race([entered.promise, task.then(failEarlyCompletion)]);
            equal(calls('setExpandableText').length, 2, 'problem and derivation installed before render wait');
            equal(
                calls('setValueText').length + calls('saveWorksheetState').length, 0,
                'completion waits for solver render');
            let newer = null;
            if (scenario.startsWith('stale')) {
                newer = WorksheetRequests.labRequests.begin('evaluate', mode);
                requests.push(newer);
            }
            events.length = 0;
            const failed = scenario.endsWith('failure');
            let payloadResponse: {ok: boolean; error?: string; svg?: string};
            if (failed)
                payloadResponse = {ok: false, error: 'fixture render failure'};
            else if (scenario === 'no SVG')
                payloadResponse = {ok: true};
            else
                payloadResponse = {ok: true, svg: '<svg/>'};
            gate.resolve(response(payloadResponse));
            await task;
            if (newer) {
                equal(
                    events.filter(event => !['setBusy', 'setActionRunning'].includes(event.name)).length, 0,
                    'stale solver continuation performs no installer effects');
                check(WorksheetRequests.labRequests.busy(), 'stale completion cannot release newer busy state');
                WorksheetRequests.labRequests.finish(newer);
            } else {
                equal(calls('setValueText')[0]?.args[0], 'native roots', 'current continuation installs solutions');
                equal(calls('saveWorksheetState').length, 1, 'current continuation persists exactly once');
                equal(calls('setValueCardVisible')[0]?.args[0], true, 'current continuation shows solution card');
                equal(
                    calls('lab_evaluation_solver').length, scenario === 'SVG' ? 1 : 0,
                    'only a current non-empty SVG replaces plain derivation');
                equal(
                    calls('scheduleSolverTexFit').length, scenario === 'SVG' ? 1 : 0,
                    'only an installed SVG schedules solver fitting');
            }
            WorksheetRequests.labRequests.finish(request);
        }
    } finally {
        // Release deferred fetches even if an assertion failed before the usual response boundary.
        for (const item of pending) {
            item.gate.resolve(new Response(
                labWire.encode({ok: false, error: 'fixture cleanup'}),
                {headers: {'Content-Type': 'application/x-protobuf'}}));
            try {
                await item.task;
            } catch (_) {
                // Preserve the original test failure while still restoring browser state.
            }
        }
        for (const request of requests)
            if (request)
                WorksheetRequests.labRequests.finish(request);
        labDOM.call = saved.call;
        window.fetch = saved.fetch;
        for (const [name, callback] of originals) Reflect.set(labTestModuleOwner(name), name, callback);
        Reflect.set(WorksheetPersistence.persistence, 'saveCalendar', originalCalendarSave);
        WorksheetContext.labEditorState.fullText = saved.fullText;
        WorksheetContext.labEditorState.displayText = saved.displayText;
        WorksheetContext.expr.value = saved.editorBody;
        WorksheetContext.labEditorState.lastInput = saved.lastInput;
        for (const mode of modes) WorksheetContext.modeEditorText[mode] = saved.modeText[mode];
        WorksheetWorkspace.presentation.state.lastTex = saved.lastTex;
        WorksheetWorkspace.presentation.state.lastDerivativeExpression = saved.lastDerivativeExpression;
        WorksheetWorkspace.presentation.state.lastMatrixScalarExpression = saved.lastMatrixScalarExpression;
        WorksheetBindings.panel.currentVariables = saved.currentVariables;
        WorksheetBindings.panel.currentDifferentiable = saved.currentDifferentiable;
        WorksheetContext.worksheetSession.calendar.almanacLastWorksheetData = saved.almanacLastWorksheetData;
        WorksheetRequests.labRequests.modeChanged(saved.mode);
    }
};
