/**
 * @file syntax_checks.ts
 * @brief Function and matrix metadata presentation regressions.
 *
 * Exercises native syntax metadata and browser rendering after Lab readiness, including retired-script route checks.
 */

/** @brief Check native Function/matrix metadata and DOM sequentially after Lab readiness. */
window.checkLabSyntax = async function checkLabSyntax(): Promise<void> {
    await window.checkLabEvaluationInstall();
    await window.checkLabBindingCommit();
    /** @brief Report a failed syntax presentation assertion. */
    function check(condition: unknown, message: string): void {
        if (!condition)
            throw new Error(`Function syntax: ${message}`);
    }

    /** @brief Join every native span, optionally using its displayed matrix heading. */
    function spanText(spans: SyntaxFixtureSpan[], displayHeadings: boolean): string {
        let text = '';
        for (const span of spans) {
            const value = displayHeadings && span.kind === 'heading' ? span.display : span.text;
            text += value ?? '';
        }
        return text;
    }

    /** @brief Count headings while visiting each span of one small native fixture. */
    function headingCount(entry: SyntaxFixtureEntry): number {
        let count = 0;
        for (const span of entry.spans) {
            if (span.kind === 'heading')
                ++count;
        }
        return count;
    }

    /** @brief Select a heading-bearing entry from the small eigendecomposition fixture. */
    function hasHeading(entry: SyntaxFixtureEntry): boolean {
        return headingCount(entry) > 0;
    }

    /** @brief Retain a rejected preparation for its explicit stale-context assertion. */
    function preparationError(error: unknown): unknown {
        return error;
    }
    /** @brief Select a fixture mode and project its controls and card visibility as the real tab flow does. */
    function selectMode(mode: WorksheetMode): void {
        WorksheetWorkspace.mode.setMode(mode);
        WorksheetWorkspace.presentation.syncModeUI();
    }
    const savedMode = WorksheetWorkspace.mode.currentMode();
    const savedState = WorksheetPersistence.history.snapshot();
    WorksheetWorkspace.presentation.saveCurrentModeResultState();
    const savedResults = {...WorksheetWorkspace.presentation.resultStates};
    const savedValue = WorksheetContext.value.textContent;
    const host = document.createElement('div');
    document.body.appendChild(host);
    try {
        const removed = await labHttp.fetch('/js/result_text.js');
        check(
            removed.status === 404 && !labApplication.definitionScripts.includes('result_text'),
            'obsolete result-text script remains');
        const removedEditor = await labHttp.fetch('/js/editor.js');
        check(
            removedEditor.status === 404 && !labApplication.definitionScripts.includes('editor'), 'obsolete editor script remains');
        selectMode('expression');
        WorksheetRequests.labRequests.modeChanged('expression');
        const originalFetch = labHttp.fetch;
        const queued: ((response: MarsTransportResponse) => void)[] = [];
        const preparations: Promise<unknown>[] = [];
        const fixture = 'editor context regression fixture';
        /** @brief Return a fresh response whose payload is decoded asynchronously. */
        function reply(): MarsTransportResponse {
            return Object.assign(new Response(), {
                /** @brief Supply the fixed editor metadata after transport completion. */
                async labData() {
                    return {ok: true, editor: {text: fixture, body: 'new context'}};
                }
            });
        }

        try {
            /** @brief Hold presentation responses until the scenario chooses their order. */
            labHttp.fetch = function fetchPresentation(url): Promise<MarsTransportResponse> {
                check(url === '/presentation', 'unexpected request during editor fixture');
                return new Promise(function queueResponse(resolve) {
                    queued.push(resolve);
                });
            };
            const old = WorksheetRequests.presentation.prepareLabEditor(fixture).catch(preparationError);
            preparations.push(old);
            selectMode('matrix');
            selectMode('expression');
            const fresh = WorksheetRequests.presentation.prepareLabEditor(fixture);
            preparations.push(fresh);
            check(queued.length === 2, 'new context reused stale editor preparation');
            queued[0](reply());
            check(((await old) as Error | undefined)?.name === 'AbortError', 'old preparation was not rejected');
            check(!WorksheetResults.labEvaluationView.caches.editors.has(fixture), 'stale preparation populated the editor cache');
            const shared = WorksheetRequests.presentation.prepareLabEditor(fixture);
            preparations.push(shared);
            check(queued.length === 2, 'old finaliser removed the fresh pending request');
            queued[1](reply());
            const [first, second] = await Promise.all([fresh, shared]);
            check(first === second && first.body === 'new context', 'same-context preparation was not shared');
            check(!WorksheetRequests.presentation.pending.has(fixture), 'completed preparation retained its request');
        } finally {
            for (const resolve of queued)
                resolve(reply());
            await Promise.allSettled(preparations);
            labHttp.fetch = originalFetch;
            WorksheetResults.labEvaluationView.caches.editors.delete(fixture);
        }
        /** @brief Check exact function text, native token coverage and installed markup. */
        async function checkFunction(request: WorksheetRequests.MarsApiRequest): Promise<void> {
            const {response, data} = await WorksheetRequests.evaluationTransport.fetchEvaluation('{ x+2 | x = 3 }', '', '', '', '', request);
            check(WorksheetRequests.labRequests.outcome(request, response, data) === 2, 'native evaluation failed');
            const sources =
                [data.display_function || data.function || '', data.full_display_function || data.function || ''];
            for (const source of sources) {
                check(
                    source && !!labDOM.call('lab_result_is_function', WorksheetResults.labEvaluationView.caches.functions, String(source || '')),
                    'exact combined Function source has no lexical metadata');
                labDOM.call('lab_result_text_render', WorksheetResults.labEvaluationView.caches, host, String(source || ''), 1);
                check(host.textContent === source, 'highlighting changed full native text, declarations or whitespace');
                check(host.querySelector('.function-token-keyword'), 'native keyword span missing');
                check(host.querySelector('.function-token-number'), 'native number span missing');
                const entry = WorksheetResults.labEvaluationView.caches.functions.get(source as string) as SyntaxFixtureEntry;
                check(
                    typeof entry.html === 'string' && host.innerHTML === entry.html,
                    'browser did not install the native Function markup');
                check(
                    spanText(entry.spans, false) === source,
                    'native spans do not cover the entire card');
            }
        }
        await WorksheetRequests.labRequests.run('evaluate', 'expression', checkFunction);

        /** @brief Native role markup follows conversion-button colours across live theme changes. */
        function checkBindingThemeSources(sources: readonly string[]): void {
            const controls = document.createElement('div');
            controls.innerHTML = '<div class="variable-value-box"><button class="card-action variable-toggle">→ Constant</button></div>' +
                '<div class="variable-value-box constant-value-box"><button class="card-action variable-toggle">→ Variable</button></div>';
            document.body.append(controls);
            const constantButton = controls.querySelector<HTMLElement>('.variable-toggle')!;
            const variableButton = controls.querySelector<HTMLElement>('.constant-value-box .variable-toggle')!;
            // Compare settled palette values while the real controls retain their colour transitions.
            constantButton.style.transition = 'none';
            variableButton.style.transition = 'none';
            const savedSkin = document.documentElement.getAttribute('data-skin');
            try {
                for (let card = 0; card < sources.length; ++card) {
                    const source = String(sources[card] || '');
                    const functionCard = card === sources.length - 1;
                    labDOM.call('lab_result_text_render', WorksheetResults.labEvaluationView.caches, host, source,
                        functionCard ? 1 : 2);
                    check(host.textContent === source && !source.includes('\u001b'), 'role markup changed copied source');
                    if (functionCard) {
                        check(!host.querySelector('.binding-token-constant, .binding-token-variable'),
                            'Function card received Expression binding colours');
                        check(host.querySelector('.function-token-keyword') && host.querySelector('.function-token-number'),
                            'Function card lost its ordinary syntax highlighting');
                        continue;
                    }
                    const constant = host.querySelector<HTMLElement>('.binding-token-constant')!;
                    const variable = host.querySelector<HTMLElement>('.binding-token-variable')!;
                    check(constant && variable, 'native constant/variable role markup missing');
                    const skinCount = document.querySelector<HTMLSelectElement>('#skinSelect')!.options.length;
                    for (let skin = 0; skin < skinCount; ++skin) {
                        document.documentElement.setAttribute('data-skin', String(skin));
                        check(getComputedStyle(constant).color === getComputedStyle(constantButton).color,
                            `constant result ${getComputedStyle(constant).color} differs from its conversion button ` +
                            `${getComputedStyle(constantButton).color} in theme ${skin}`);
                        check(getComputedStyle(variable).color === getComputedStyle(variableButton).color,
                            `variable result differs from its conversion button in theme ${skin}`);
                        check(getComputedStyle(constant).color !== getComputedStyle(variable).color,
                            `binding roles share a colour in theme ${skin}`);
                        const value = host.querySelector<HTMLElement>('.binding-token-constant .function-token-number');
                        check(!value || getComputedStyle(value).color === getComputedStyle(constant).color,
                            'binding value did not inherit its role colour');
                    }
                }
            } finally {
                if (savedSkin === null)
                    document.documentElement.removeAttribute('data-skin');
                else
                    document.documentElement.setAttribute('data-skin', savedSkin);
                controls.remove();
            }
        }

        /** @brief Check expression roles before reusing the same theme assertions for matrix cards. */
        async function checkBindingColours(request: WorksheetRequests.MarsApiRequest): Promise<void> {
            const {response, data} = await WorksheetRequests.evaluationTransport.fetchEvaluation(
                '{ x^2+c | x = [1,2,3]; c = 4 }', '', '', '', '', request);
            check(WorksheetRequests.labRequests.outcome(request, response, data) === 2, 'binding-colour evaluation failed');
            checkBindingThemeSources([
                String(data.display_expression || data.expression || ''),
                String(data.display_function || data.function || '')
            ]);
        }
        await WorksheetRequests.labRequests.run('evaluate', 'expression', checkBindingColours);

        /** @brief Matrix inline, multiline and Function bindings follow the active theme without altering source. */
        async function checkMatrixBindingColours(request: WorksheetRequests.MarsApiRequest): Promise<void> {
            const {response, data} = await WorksheetRequests.evaluationTransport.fetchMatrixEvaluation({
                matrixText: '{ (x,c;0,x) | x = ?; c = 2/7 }', operation: 'eval', skipSave: true, request
            });
            check(WorksheetRequests.labRequests.outcome(request, response, data) === 2, 'matrix binding-colour evaluation failed');
            checkBindingThemeSources([
                String(data.expression || ''), String(data.expression_pretty || ''), String(data.function || '')
            ]);
        }
        selectMode('matrix');
        await WorksheetRequests.labRequests.run('evaluate', 'matrix', checkMatrixBindingColours);

        /** @brief Click the real conversion control and await both binding controls and native result colours. */
        async function checkBindingKindToggle(source: string): Promise<void> {
            const original = WorksheetBindings.controller.toggleBindingKind;
            let pending: Promise<void> | null = null;
            /** @brief Observe completion without replacing the conversion handler or its effects. */
            function observeToggle(binding: WorksheetBinding): Promise<void> {
                pending = original(binding);
                return pending;
            }
            WorksheetBindings.controller.toggleBindingKind = observeToggle;
            try {
                await WorksheetRequests.presentation.prepareLabEditor(source);
                WorksheetBindings.controller.setExpressionEditor(source);
                WorksheetContext.matrixOperation.value = 'eval';
                await WorksheetWorkspace.mode.evaluateCurrentMode({skipHistoryUpdate: true});
                for (const constant of [true, false]) {
                    pending = null;
                    const readyDeadline = performance.now() + 5000;
                    let button: HTMLButtonElement | null;
                    do {
                        await new Promise<void>(resolve => requestAnimationFrame(() => resolve()));
                        button = WorksheetContext.variableValues.querySelector<HTMLButtonElement>('.variable-toggle');
                    } while ((!button || button.disabled || WorksheetRequests.labRequests.busy()) &&
                        performance.now() < readyDeadline);
                    check(button && !button.disabled, 'binding conversion button did not become ready');
                    button!.click();
                    check(pending, `binding button did not invoke its handler in ${WorksheetWorkspace.mode.currentMode()}`);
                    await pending;
                    const deadline = performance.now() + 5000;
                    let row: HTMLElement | null;
                    do {
                        await new Promise<void>(resolve => requestAnimationFrame(() => resolve()));
                        row = WorksheetContext.variableValues.querySelector<HTMLElement>('.variable-value-box');
                    } while (row?.classList.contains('constant-value-box') !== constant && performance.now() < deadline);
                    check(row?.classList.contains('constant-value-box') === constant, 'binding conversion did not refresh its role');
                    check(row!.querySelector('.variable-toggle')!.getAttribute('aria-label') ===
                        `Convert x to a ${constant ? 'variable' : 'constant'}`, 'binding conversion caption did not reverse');
                    const text = WorksheetBindings.editor.currentExpressionText();
                    const bindings = WorksheetBindings.editor.labEditorData(text)?.bindings || [];
                    check(bindings.some(binding => binding.name === 'x' && binding.kind === (constant ? 'constant' : 'variable')),
                        `binding conversion lost its declaration in ${WorksheetWorkspace.mode.currentMode()}: ${text}`);
                    check(WorksheetContext.parsed.querySelector(constant ? '.binding-token-constant' : '.binding-token-variable'),
                        'converted result did not change colour without another evaluation click');
                }
            } finally {
                WorksheetBindings.controller.toggleBindingKind = original;
            }
        }
        await checkBindingKindToggle('(1, 2; 3, 4)^x');
        selectMode('expression');
        await checkBindingKindToggle('x+1');

        /** @brief Invalid equation input shows one useful error card; valid input restores ordinary result cards. */
        async function checkEquationErrors(): Promise<void> {
            const formula = 'acos(2 - sin(xy))';
            selectMode('equation');
            await WorksheetRequests.presentation.prepareLabEditor(formula);
            WorksheetBindings.controller.setExpressionEditor(formula);
            labDOM.call('lab_layout_expand', null, 2);
            labDOM.call('lab_layout_expand', WorksheetContext.rendered.closest('.result-card'), 1);
            check(WorksheetContext.rendered.closest('.result-card')!.classList.contains('expanded-card'),
                'equation error fixture did not expand the first result card');
            await WorksheetWorkspace.mode.evaluateCurrentMode({skipHistoryUpdate: true});
            check(!document.getElementById('resultPane')!.classList.contains('card-expanded'),
                'equation error left the first result card expanded');
            check(WorksheetContext.rendered.classList.contains('error'), 'formula without equality was accepted as an equation');
            check(WorksheetContext.rendered.textContent ===
                "Enter an equation with '=' or '=='. To evaluate a formula, use Expression mode.",
                'equation error exposes duplicate or internal parser diagnostics');
            check(WorksheetContext.renderedTitle.textContent === 'Error', 'diagnostic card retains a mathematical result title');
            for (const node of [WorksheetContext.parsed, WorksheetContext.functionStyle, WorksheetContext.value]) {
                const card = node.closest<HTMLElement>('.result-card')!;
                check(getComputedStyle(card).display === 'none', 'failed calculation leaves an empty result card visible');
            }
            const valid = '{ x = 1 | x = ? }';
            await WorksheetRequests.presentation.prepareLabEditor(valid);
            WorksheetBindings.controller.setExpressionEditor(valid);
            await WorksheetWorkspace.mode.evaluateCurrentMode({skipHistoryUpdate: true});
            check(!WorksheetContext.rendered.classList.contains('error'), 'valid equation did not clear the error');
            check(WorksheetContext.renderedTitle.textContent !== 'Error', 'valid equation did not restore its result title');
            for (const node of [WorksheetContext.parsed, WorksheetContext.functionStyle])
                check(getComputedStyle(node.closest<HTMLElement>('.result-card')!).display !== 'none',
                    `valid equation did not restore ${node.id}: ` +
                    node.closest<HTMLElement>('.result-card')!.className);
            selectMode('expression');
            await WorksheetRequests.presentation.prepareLabEditor(formula);
            WorksheetBindings.controller.setExpressionEditor(formula);
            await WorksheetWorkspace.mode.evaluateCurrentMode({skipHistoryUpdate: true});
            check(!WorksheetContext.rendered.classList.contains('error') && WorksheetContext.parsed.textContent!.trim(),
                'formula cannot be evaluated in Expression mode after equation validation fails');
        }
        await checkEquationErrors();

        /** @brief Automatic plotting suppresses an unsupported surface and restores the card for a valid surface. */
        async function checkUnavailableEquationPlot(): Promise<void> {
            const requests = WorksheetRequests.labRequests, original = requests.run;
            let pendingPlot: Promise<unknown> | null = null;
            /** @brief Observe the real background plot request without replacing its transport or native decisions. */
            function observePlot<T>(operation: string, mode: string, callback: WorksheetRequests.MarsApiRequestAction<T>,
                options: WorksheetRequests.MarsApiOptions = {}): Promise<T | undefined> {
                const task = original(operation, mode, callback, options);
                if (operation === 'plot')
                    pendingPlot = task;
                return task;
            }
            requests.run = observePlot;
            try {
                selectMode('equation');
                for (const source of ['z=acos(2-sin(x*y))', 'x^2+y^2+z^2=1', 'z=acos(sin(2-x*y))']) {
                    pendingPlot = null;
                    await WorksheetRequests.presentation.prepareLabEditor(source);
                    WorksheetBindings.controller.setExpressionEditor(source);
                    labDOM.call('lab_plot_controls_reset');
                    await WorksheetWorkspace.mode.evaluateCurrentMode({skipHistoryUpdate: true});
                    check(!WorksheetContext.rendered.classList.contains('error'), 'equation evaluation failed before plotting');
                    check(pendingPlot, 'automatic equation plot was not requested');
                    const equationText = WorksheetContext.parsed.textContent;
                    await pendingPlot;
                    const card = document.getElementById('plotCard')!, plot = document.getElementById('plotRendered')!;
                    if (source === 'z=acos(2-sin(x*y))') {
                        check(card.classList.contains('hidden') && !plot.textContent && !plot.querySelector('svg'),
                            'curve-only equation retains an inappropriate surface plot or its controls');
                        check(!WorksheetContext.rendered.classList.contains('error') &&
                            WorksheetContext.rendered.querySelector('svg') && equationText!.trim() &&
                            WorksheetContext.parsed.textContent === equationText,
                            'unavailable plot removed the valid equation result');
                    } else if (source === 'x^2+y^2+z^2=1') {
                        check(!card.classList.contains('hidden') && plot.querySelector('[data-surface]'),
                            'a valid surface did not restore the Plot card');
                        const chart = plot.querySelector('[data-surface]');
                        const lower = document.getElementById('plotLower') as HTMLInputElement;
                        const upper = document.getElementById('plotUpper') as HTMLInputElement;
                        const oldLower = lower.value, oldUpper = upper.value;
                        try {
                            lower.value = '100';
                            upper.value = '101';
                            await WorksheetRequests.plots.takeCalculus('x', 'plot', null, true, true);
                            check(!card.classList.contains('hidden') && plot.querySelector('[data-surface]') === chart,
                                'an empty viewport update removed the previous valid surface and its navigation');
                        } finally {
                            lower.value = oldLower;
                            upper.value = oldUpper;
                        }
                    } else {
                        const chart = plot.querySelector<SVGSVGElement>('[data-surface]')!;
                        const view = chart && labSurfacePreview.prepare(chart);
                        check(!card.classList.contains('hidden') && chart?.dataset.mesh === 'false' && view?.volume.autoHeight,
                            'explicit equation height is still treated as an implicit clipped volume: ' +
                            JSON.stringify({mesh: chart?.dataset.mesh, auto: view?.volume.autoHeight,
                                first: (document.getElementById('plotFirst') as HTMLInputElement).value,
                                second: (document.getElementById('plotSecond') as HTMLInputElement).value,
                                scale: (document.getElementById('plotScale') as HTMLInputElement).value}));
                        check(Number(chart.dataset.zMin) < 0.429 && Number(chart.dataset.zMax) > 0.430,
                            'automatic equation height excludes the centre of the surface');
                        const zoom = document.getElementById('plotZoom') as HTMLInputElement;
                        for (const exponent of [1, -1]) {
                            const previous = plot.querySelector<SVGSVGElement>('[data-surface]')!;
                            zoom.dispatchEvent(new PointerEvent('pointerdown', {bubbles: true, button: 0, isPrimary: true}));
                            zoom.value = String(exponent);
                            zoom.dispatchEvent(new Event('input', {bubbles: true}));
                            const preview = labSurfacePreview.prepare(previous)!;
                            check(preview.volume.autoHeight &&
                                (document.getElementById('plotScale') as HTMLInputElement).value === 'auto',
                                'zoom changed an explicit equation to manual height clipping');
                            zoom.dispatchEvent(new PointerEvent('pointerup', {bubbles: true, button: 0, isPrimary: true}));
                            const deadline = performance.now() + 25000;
                            while ((previous.isConnected || WorksheetRequests.labRequests.busy() ||
                                    labSurfacePreview.snapshot()?.volume.dirty) && performance.now() < deadline)
                                await new Promise<void>(resolve => window.setTimeout(resolve, 25));
                            const refined = plot.querySelector<SVGSVGElement>('[data-surface]')!;
                            check(!previous.isConnected && refined?.dataset.mesh === 'false' &&
                                Number(refined.dataset.zMin) < 0.429 && Number(refined.dataset.zMax) > 0.430 &&
                                !labSurfacePreview.snapshot()?.volume.dirty,
                                'zoom refinement cut away the centre of the explicit equation surface');
                            if (exponent < 0) {
                                const before = labSurfacePreview.prepare(refined)!;
                                const bounds = [...before.volume.bounds], orientation = [...before.orientation];
                                for (const [id, angle] of [['plotAzimuth', '210'], ['plotElevation', '45']]) {
                                    const control = document.getElementById(id) as HTMLInputElement;
                                    control.value = angle;
                                    control.dispatchEvent(new Event('input', {bubbles: true}));
                                }
                                await new Promise<void>(resolve => requestAnimationFrame(() => resolve()));
                                const rotated = labSurfacePreview.prepare(refined)!;
                                check(rotated.volume.autoHeight && bounds.every((value, i) => value === rotated.volume.bounds[i]) &&
                                    orientation.some((value, i) => Math.abs(value - rotated.orientation[i]) > 0.01),
                                    'rotating the zoomed-out equation changed its coordinate volume or failed to rotate');
                            }
                        }
                    }
                }
            } finally {
                requests.run = original;
                selectMode('expression');
            }
        }
        await checkUnavailableEquationPlot();

        /** @brief Check native small-value notation without changing the source metadata. */
        async function checkSmallValue(request: WorksheetRequests.MarsApiRequest): Promise<void> {
            const {response, data} = await WorksheetRequests.evaluationTransport.fetchEvaluation('exp(-20)', '', '', '', '', request);
            check(WorksheetRequests.labRequests.outcome(request, response, data) === 2, 'small-value evaluation failed');
            labDOM.call('lab_result_text_render', WorksheetResults.labEvaluationView.caches, host, data.value, 2);
            check(host.textContent.includes('×10⁻⁹'), 'Value card retained machine exponent notation');
            check(!/[eE][+-]?\d/.test(host.textContent), 'Value card contains an e/E exponent');
            check((WorksheetResults.labEvaluationView.caches.headings.get(data.value as string) as SyntaxFixtureEntry | undefined)?.source === data.value, 'raw numeric source was changed');
        }
        await WorksheetRequests.labRequests.run('evaluate', 'expression', checkSmallValue);
        const {response, data} = await WorksheetRequests.evaluationTransport.fetchMatrixEvaluation(
            {matrixText: '(1,0;0,2)', operation: 'eigendecompose', operand: '', skipSave: true}) as SyntaxFixtureResult;
        check(response.ok && data.ok !== false, 'native matrix evaluation failed');
        const entries = data.presentation?.matrix_headings || [];
        const headingEntry = entries.find(hasHeading)!;
        check(headingEntry, 'native eigendecomposition lacks section heading metadata');
        for (const entry of entries) {
            labDOM.call('lab_result_text_render', WorksheetResults.labEvaluationView.caches, host, String(entry.source || ''), 2);
            check(
                host.textContent === spanText(entry.spans, true),
                'matrix DOM differs from native presentation spans');
            check(
                host.querySelectorAll('.matrix-section-heading').length ===
                    headingCount(entry),
                'matrix heading classes differ from native metadata');
        }
        const unknown = ' EIGENVALUES\n<em>not native metadata</em>';
        await WorksheetResults.cards.setMatrixPrettyResult('1.5·(1/3, f(x,y); 1e-20, [a+b]) + (2, 3; 4, 5)', '', host);
        check(
            host.querySelectorAll('.matrix-term-display').length === 2 &&
                host.querySelectorAll('.matrix-cell').length === 8 &&
                host.querySelector<HTMLElement>('.matrix-factor')!.textContent === '1.5' &&
                host.querySelectorAll('.matrix-cell')[1].textContent === 'f(x,y)',
            'native matrix markup lost factors, sums or exact cells');
        check(
            host.querySelector<HTMLElement>('.matrix-grid')!.style.getPropertyValue('--matrix-columns') === '2' &&
                getComputedStyle(host.querySelector<HTMLElement>('.matrix-grid')!).gridTemplateColumns.split(' ').length === 2,
            'native matrix dimensions did not reach CSS layout');
        await WorksheetResults.cards.setMatrixPrettyResult('(<img src=x>, &; μ, 4)', '', host);
        check(
            !host.querySelector('img') && host.querySelector<HTMLElement>('.matrix-cell')!.textContent === '<img src=x>',
            'matrix cells were interpreted as HTML');
        await WorksheetResults.cards.setMatrixPrettyResult('(1,2;3)', 'ragged fallback', host);
        check(
            host.textContent === 'ragged fallback' && !host.querySelector<HTMLElement>('.matrix-grid')!,
            'ragged matrix lost fallback');
        labDOM.call('lab_result_text_render', WorksheetResults.labEvaluationView.caches, host, String(unknown || ''), 2);
        check(
            host.textContent === unknown && !host.querySelector('span, em'),
            'unknown text must stay literal and unparsed');
        const saved = WorksheetResults.labEvaluationView.caches.headings.get(headingEntry.source);
        try {
            WorksheetResults.labEvaluationView.caches.headings.set(
                headingEntry.source, {source: headingEntry.source, spans: [{text: 'stale', kind: 'heading'}]});
            labDOM.call('lab_result_text_render', WorksheetResults.labEvaluationView.caches, host, String(headingEntry.source || ''), 2);
            check(
                host.textContent === headingEntry.source && !host.querySelector('span'),
                'stale spans must fall back to exact text');
        } finally {
            WorksheetResults.labEvaluationView.caches.headings.set(headingEntry.source, saved);
        }
        const integralResponse = await labHttp.fetch('/integrator-eval', {
            method: 'POST',
            body: labWire.encode({expression: 'x', bounds: [{name: 'x', lo: '0', hi: '1'}], precision: 17})
        });
        const integralData = await integralResponse.labData() as SyntaxFixtureData;
        check(
            integralResponse.ok && integralData.ok !== false,
            `native integrator evaluation failed: ${integralData.error || integralResponse.status}`);
        const integralText = integralData.presentation?.integrator!;
        check(
            typeof integralText?.detail_text === 'string' && typeof integralText?.value_text === 'string',
            'native integrator card text metadata missing');
        check(
            integralText.detail_text.length > 0 && integralText.value_text.length > 0,
            'native integrator card text empty');
        labDOM.call('lab_result_text_render', WorksheetResults.labEvaluationView.caches, host, String(integralText.detail_text || ''), 0);
        check(host.textContent === integralText.detail_text, 'integrator detail DOM changed native text');
        labDOM.call('lab_result_text_render', WorksheetResults.labEvaluationView.caches, host, String(integralText.value_text || ''), 0);
        check(host.textContent === integralText.value_text, 'integrator value DOM changed native text');
    } finally {
        host.remove();
        selectMode(savedMode);
        WorksheetRequests.labRequests.modeChanged(savedMode);
        await WorksheetPersistence.navigation.restore(savedState);
        WorksheetWorkspace.presentation.resultStates = savedResults;
        WorksheetWorkspace.presentation.restoreModeResultState(savedMode);
        WorksheetWorkspace.presentation.syncModeUI();
        check(WorksheetContext.value.textContent === savedValue, 'syntax fixture did not restore its original result');
    }
};
