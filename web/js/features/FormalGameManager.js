class FormalGameManager {
  constructor(repository, audioManager, eventBinder) {
    this.repository = repository;
    this.audioManager = audioManager;
    this.eventBinder = eventBinder;
    this.originalCheckWin = null;
  }

  init() {
    this.installGlobalApi();
    this.bindStartButton();
    this.replaceSolveButtonIfFormalMode();
  }

  installGlobalApi() {
    window.openFormalMap = this.openMap.bind(this);
    window.renderFormalMap = this.renderMap.bind(this);
    window.loadFormalLevel = this.loadLevel.bind(this);
    window.showSolutionUltimate = this.showSolution.bind(this);
    window.showSolutionUltimateGuestAllowed = this.showSolution.bind(this);
    window.showSolutionWithFormalLimit = this.showSolution.bind(this);

    this.originalCheckWin = typeof checkWin === 'function' ? checkWin : null;
    const manager = this;

    window.checkWin = function() {
      if (manager.isFormalMode() && manager.isSolved()) {
        manager.completeWin();
        return;
      }

      if (manager.originalCheckWin) manager.originalCheckWin();
    };
  }

  isFormalMode() {
    try {
      return currentPlayMode === 'formal' || window.currentPlayMode === 'formal';
    } catch (e) {
      return window.currentPlayMode === 'formal';
    }
  }

  currentIndex() {
    try {
      return currentFormalIndex || window.currentFormalIndex || 0;
    } catch (e) {
      return window.currentFormalIndex || 0;
    }
  }

  setCurrentIndex(index) {
    try { currentPlayMode = 'formal'; } catch (e) {}
    try { currentFormalIndex = index; } catch (e) {}
    window.currentPlayMode = 'formal';
    window.currentFormalIndex = index;
  }

  getProgressOwner() {
    try {
      if (typeof getFormalProgressOwner === 'function') return getFormalProgressOwner();
    } catch (e) {}

    const user = (typeof getCurrentUser === 'function') ? getCurrentUser() : null;
    if (user) return { type: 'user', name: currentUserName || 'User', data: user };

    if (typeof loadGuestFormalProgress === 'function') {
      return { type: 'guest', name: 'Guest', data: loadGuestFormalProgress() };
    }

    return { type: 'guest', name: 'Guest', data: { formalUnlocked: 1, formalCompleted: 0 } };
  }

  saveProgress(mutator) {
    try {
      if (typeof updateFormalProgressOwner === 'function') {
        updateFormalProgressOwner(mutator);
        return;
      }
    } catch (e) {}

    const owner = this.getProgressOwner();

    if (owner.type === 'user' && typeof updateCurrentUser === 'function') {
      updateCurrentUser(mutator);
    } else if (typeof loadGuestFormalProgress === 'function' && typeof saveGuestFormalProgress === 'function') {
      const guest = loadGuestFormalProgress();
      mutator(guest);
      saveGuestFormalProgress(guest);
    }
  }

  bindStartButton() {
    const button = document.getElementById('startFormalBtn');
    this.eventBinder.replaceAndBind(button, 'oopFormalStart', 'click', (event) => {
      event.preventDefault();
      event.stopPropagation();
      this.openMap();
    }, true);
  }

  openMap() {
    if (typeof closeStartOptions === 'function') closeStartOptions();
    this.renderMap();
    document.getElementById('formalMapOverlay')?.classList.remove('hide');
  }

  renderMap() {
    const stage = document.getElementById('formalMapStage');
    if (!stage) return;

    const owner = this.getProgressOwner();
    const progress = owner.data || { formalUnlocked: 1, formalCompleted: 0 };
    const unlocked = Math.max(1, progress.formalUnlocked || 1);
    const completed = progress.formalCompleted || 0;

    const info = document.getElementById('formalUserInfo');
    if (info) info.textContent = `${owner.name || 'Guest'}｜已完成 ${completed}/10`;

    const positions = [[10,62],[20,38],[32,54],[42,28],[53,48],[63,32],[73,55],[82,36],[90,62],[95,28]];
    stage.innerHTML = '';

    for (let i = 0; i < positions.length - 1; i++) {
      const [x1, y1] = positions[i];
      const [x2, y2] = positions[i + 1];
      const dx = x2 - x1;
      const dy = y2 - y1;

      const line = document.createElement('div');
      line.className = 'formal-route-line';
      line.style.left = x1 + '%';
      line.style.top = y1 + '%';
      line.style.width = Math.sqrt(dx * dx + dy * dy) + '%';
      line.style.transform = `rotate(${Math.atan2(dy, dx)}rad)`;
      stage.appendChild(line);
    }

    for (let i = 0; i < this.repository.count(); i++) {
      const index = i + 1;
      const meta = this.repository.getMeta(index);
      const node = document.createElement('button');

      node.type = 'button';
      node.className = 'formal-node ' + (index <= completed ? 'done ' : index <= unlocked ? 'unlocked ' : 'locked ');
      node.style.left = positions[i][0] + '%';
      node.style.top = positions[i][1] + '%';
      node.innerHTML = `<b>${String(index).padStart(2, '0')}</b><strong>${meta.title}</strong><span>${index <= unlocked ? meta.desc : '🔒 完成前一關解鎖'}</span>`;

      node.addEventListener('click', () => {
        if (index > unlocked) {
          alert('請先完成前一關');
          return;
        }

        this.loadLevel(index);
      });

      stage.appendChild(node);
    }

    try { fitFormalMapNoScrollPatch?.(); } catch (e) {}
  }

  loadLevel(index) {
    const text = this.repository.getLevel(index);
    const meta = this.repository.getMeta(index);

    if (!text) {
      alert('找不到正式關卡 ' + index);
      return;
    }

    try {
      level = parseLevel(text);
      this.setCurrentIndex(index);

      showHints = false;
      solutionCache = null;
      won = false;
      placements.clear();
      selected = null;
      selectedBoardId = null;
      keyboardCursor = null;

      document.getElementById('levelTitle').textContent = 'Δ-F ' + String(50000 + index);
      document.getElementById('levelCounter').textContent = `${index} / 10`;

      if (typeof closeFormalMap === 'function') closeFormalMap();
      if (typeof closeStartOptions === 'function') closeStartOptions();

      switchToGameView(() => {
        resetGame(false);
        this.setCurrentIndex(index);
        won = false;
        placements.clear();
        selected = null;
        selectedBoardId = null;
        keyboardCursor = null;

        setStatus(`正式遊戲：${meta.title}｜${meta.tag}`);
        renderAll();

        setTimeout(() => this.replaceSolveButtonIfFormalMode(), 0);
        setTimeout(() => this.replaceSolveButtonIfFormalMode(), 250);
      });
    } catch (error) {
      alert('正式關卡格式錯誤：' + error.message);
    }
  }

  replaceSolveButtonIfFormalMode() {
    const button = document.getElementById('solveBtn');
    if (!button) return;

    this.eventBinder.replaceAndBind(button, 'oopFormalSolve', 'click', (event) => {
      if (!this.isFormalMode()) return;

      event.preventDefault();
      event.stopPropagation();
      event.stopImmediatePropagation();
      this.showSolution();
    }, true);

    const solveButton = document.getElementById('solveBtn');
    if (solveButton) {
      solveButton.disabled = false;
      solveButton.removeAttribute('disabled');
      solveButton.classList.remove('locked-solve');
      solveButton.textContent = '自動解題';
    }
  }

  countPlacedCells() {
    const colorCount = level.colorCount || 1;
    const rows = Array.from({ length: colorCount }, () => Array(level.rows).fill(0));
    const cols = Array.from({ length: colorCount }, () => Array(level.cols).fill(0));

    (level.fixed || []).forEach((group) => {
      (group.cells || []).forEach(([row, col]) => {
        if (row >= 0 && row < level.rows && col >= 0 && col < level.cols) {
          rows[group.color][row]++;
          cols[group.color][col]++;
        }
      });
    });

    placements.forEach((piece) => {
      piece.shape.forEach((line, dr) => {
        line.forEach((value, dc) => {
          if (!value) return;

          const row = piece.row + dr;
          const col = piece.col + dc;

          if (row >= 0 && row < level.rows && col >= 0 && col < level.cols) {
            rows[piece.color][row]++;
            cols[piece.color][col]++;
          }
        });
      });
    });

    return { rows, cols };
  }

  isSolved() {
    if (!level) return false;
    if (placements.size !== (level.parts || []).length) return false;

    const counts = this.countPlacedCells();
    const colorCount = level.colorCount || 1;

    for (let color = 0; color < colorCount; color++) {
      for (let row = 0; row < level.rows; row++) {
        if ((level.rowTargets[color][row] || 0) !== (counts.rows[color][row] || 0)) return false;
      }

      for (let col = 0; col < level.cols; col++) {
        if ((level.colTargets[color][col] || 0) !== (counts.cols[color][col] || 0)) return false;
      }
    }

    return true;
  }

  showSolution() {
    if (!this.isFormalMode()) {
      if (typeof originalShowSolutionForLimit === 'function') originalShowSolutionForLimit();
      else if (typeof showSolution === 'function') showSolution();
      return;
    }

    const index = this.currentIndex();
    const solution = this.repository.getSolution(index);

    if (!solution || !solution.length) {
      setStatus('正式關卡尚未載入驗證解答');
      return;
    }

    placements.clear();

    solutionCache = solution.map((piece) => ({
      ...piece,
      shape: cloneShape(piece.shape)
    }));

    solutionCache.forEach((piece) => {
      placements.set(piece.id, {
        ...piece,
        shape: cloneShape(piece.shape)
      });
    });

    selected = null;
    selectedBoardId = null;
    keyboardCursor = null;

    setStatus('已顯示正式關卡驗證解答');
    renderAll();

    setTimeout(() => {
      if (this.isSolved()) this.completeWin();
      else setStatus('驗證解答套用失敗，請重新載入此關');
    }, 80);
  }

  completeWin() {
    if (won) return;
    won = true;

    const index = this.currentIndex();

    this.saveProgress((progress) => {
      progress.formalCompleted = Math.max(progress.formalCompleted || 0, index);
      progress.formalUnlocked = Math.max(progress.formalUnlocked || 1, Math.min(10, index + 1));
    });

    try { updateLoginUI?.(); } catch (e) {}
    try { statusText.textContent = '模組已修復，正式關卡通過！'; } catch (e) {}
    try { sfx?.('win'); } catch (e) {}

    setTimeout(showWin, 250);

    clearTimeout(window.__formalAutoMapOopTimer);
    window.__formalAutoMapOopTimer = setTimeout(() => {
      try { hideWin(); } catch (e) {}

      blackTransition(() => {
        document.querySelector('.app-shell')?.classList.add('hide');
        document.getElementById('dashboard')?.classList.remove('hide');
        this.audioManager.playDashboardOnly();
        this.renderMap();
        document.getElementById('formalMapOverlay')?.classList.remove('hide');
      }, { switchBgmMode: 'dashboard', switchBgmTiming: 'start' });
    }, 1600);
  }
}

window.FormalGameManager = FormalGameManager;
