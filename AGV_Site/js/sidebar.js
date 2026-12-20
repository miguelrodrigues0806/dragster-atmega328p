// sidebar.js — Barra lateral deslizante partilhada por todas as páginas do AGV.LABSI
(function () {
    const currentPage = window.location.pathname.split('/').pop() || 'index.html';
    const isIndex = currentPage === 'index.html' || currentPage === '';

    // Se estiveres noutra página, os links de âncora apontam para index.html#...
    const sectionPrefix = isIndex ? '' : 'index.html';

    const sections = [
        { href: `${sectionPrefix}#hero`, label: 'Início / Visão Geral', dot: 'bg-slate-600' },
        { href: `${sectionPrefix}#hardware`, label: 'Hardware & Pinout', dot: 'bg-cyan-400' },
        { href: `${sectionPrefix}#timers`, label: 'Alocação de Timers', dot: 'bg-emerald-400' },
        { href: `${sectionPrefix}#arquitetura`, label: 'Arquitetura de Software', dot: 'bg-sky-400' },
        { href: `${sectionPrefix}#galeria`, label: 'Galeria do Projeto', dot: 'bg-amber-400' },
        { href: `${sectionPrefix}#simulador`, label: 'Simulador Timer 1', dot: 'bg-emerald-400' },
    ];

    const pages = [
        { href: 'encoders.html', label: 'Encoders', file: 'encoders.html', hover: 'hover:border-cyan-500/40 hover:text-cyan-300' },
        { href: 'motores.html', label: 'Motores (L298N)', file: 'motores.html', hover: 'hover:border-sky-500/40 hover:text-sky-300' },
        { href: 'pid.html', label: 'PID Direção', file: 'pid.html', hover: 'hover:border-cyan-500/40 hover:text-cyan-300' },
        { href: 'pid_velocidade.html', label: 'PID Velocidade', file: 'pid_velocidade.html', hover: 'hover:border-emerald-500/40 hover:text-emerald-300' },
    ];

    const sectionLinksHTML = sections.map(s => `
        <a href="${s.href}" onclick="toggleSidebar(false)"
           class="flex items-center gap-3 px-3 py-2.5 rounded-xl text-slate-300 hover:text-cyan-300 hover:bg-cyan-500/10 transition-colors">
            <span class="w-1.5 h-1.5 rounded-full ${s.dot}"></span> ${s.label}
        </a>
    `).join('');

    const pageLinksHTML = pages.map(p => {
        const active = currentPage === p.file;
        const classes = active
            ? 'bg-cyan-500/15 border-cyan-500/50 text-cyan-300'
            : `bg-slate-900/70 border-slate-800 text-slate-200 ${p.hover}`;
        return `
            <a href="${p.href}"
               class="flex items-center justify-between px-3 py-2.5 rounded-xl border transition-colors ${classes}">
                <span>${p.label}</span>
                <span class="text-[10px] font-mono ${active ? 'text-cyan-400' : 'text-slate-500'}">${p.file}</span>
            </a>
        `;
    }).join('');

    const sidebarHTML = `
        <div id="sidebar-overlay" onclick="toggleSidebar(false)"
             class="fixed inset-0 z-[60] bg-slate-950/75 backdrop-blur-sm opacity-0 pointer-events-none transition-opacity duration-300"></div>

        <aside id="sidebar-drawer"
               class="fixed top-0 left-0 z-[70] h-full w-72 max-w-[85vw] bg-[#0b1120]/95 backdrop-blur-md border-r border-slate-800 shadow-2xl transform -translate-x-full transition-transform duration-300 ease-out flex flex-col">
            <div class="h-16 px-5 border-b border-slate-800/80 flex items-center justify-between">
                <div class="flex items-center gap-2.5">
                    <span class="w-2.5 h-2.5 rounded-full bg-cyan-400 shadow-[0_0_8px_#22d3ee]"></span>
                    <span class="font-mono text-sm font-bold tracking-wider text-white">NAVEGAÇÃO</span>
                </div>
                <button onclick="toggleSidebar(false)" aria-label="Fechar menu lateral"
                        class="w-8 h-8 rounded-lg bg-slate-900 hover:bg-slate-800 border border-slate-700 text-slate-300 hover:text-white flex items-center justify-center transition-colors">
                    ✕
                </button>
            </div>

            <div class="flex-1 overflow-y-auto p-4 space-y-6">
                <div>
                    <div class="px-3 mb-2 text-[10px] font-mono uppercase tracking-widest text-slate-500">
                        Página Principal (index.html)
                    </div>
                    <nav class="space-y-1 text-sm">${sectionLinksHTML}</nav>
                </div>

                <div>
                    <div class="px-3 mb-2 text-[10px] font-mono uppercase tracking-widest text-slate-500">
                        Blocos Específicos
                    </div>
                    <nav class="space-y-1.5 text-sm">${pageLinksHTML}</nav>
                </div>
            </div>

            <div class="p-4 border-t border-slate-800/80 text-[11px] font-mono text-slate-500 flex items-center justify-between">
                <span>ATmega328P · 12 MHz</span>
                <span class="text-emerald-400">LABSI</span>
            </div>
        </aside>
    `;

    // Injeta a barra lateral no início do <body>
    document.body.insertAdjacentHTML('afterbegin', sidebarHTML);

    const drawer = document.getElementById('sidebar-drawer');
    const overlay = document.getElementById('sidebar-overlay');

    window.toggleSidebar = function (open) {
        if (open) {
            drawer.classList.remove('-translate-x-full');
            overlay.classList.remove('opacity-0', 'pointer-events-none');
            overlay.classList.add('opacity-100');
        } else {
            drawer.classList.add('-translate-x-full');
            overlay.classList.add('opacity-0', 'pointer-events-none');
            overlay.classList.remove('opacity-100');
        }
    };

    // Liga automaticamente o botão do header
    const openBtn = document.getElementById('sidebar-open-btn');
    if (openBtn) {
        openBtn.addEventListener('click', () => window.toggleSidebar(true));
    }

    // Fecha com a tecla Escape
    document.addEventListener('keydown', (e) => {
        if (e.key === 'Escape') window.toggleSidebar(false);
    });
})();