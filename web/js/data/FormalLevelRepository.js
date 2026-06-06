class FormalLevelRepository {
  constructor() {
    this.levels = this.readGlobal('FORMAL_TXT_FINAL_VERIFIED')
      || this.readGlobal('FORMAL_LEVEL_TEXTS_VERIFIED')
      || this.readGlobal('FORMAL_LEVEL_TEXTS_STABLE')
      || [];

    this.meta = this.readGlobal('FORMAL_META_FINAL_VERIFIED')
      || this.readGlobal('FORMAL_LEVEL_META_VERIFIED')
      || this.readGlobal('FORMAL_LEVEL_META_STABLE')
      || [];

    this.solutions = this.readGlobal('FORMAL_SOL_FINAL_VERIFIED')
      || this.readGlobal('FORMAL_SOLUTIONS_VERIFIED')
      || this.readGlobal('FORMAL_SOLUTIONS_STABLE')
      || [];
  }

  readGlobal(name) {
    try {
      return Function(`return (typeof ${name} !== "undefined") ? ${name} : null;`)();
    } catch (e) {
      return null;
    }
  }

  getLevel(index) {
    return this.levels[index - 1] || null;
  }

  getMeta(index) {
    return this.meta[index - 1] || { title: `正式關卡 ${index}`, tag: '正式遊戲', desc: '' };
  }

  getSolution(index) {
    return this.solutions[index - 1] || null;
  }

  count() {
    return this.levels.length;
  }
}

window.FormalLevelRepository = FormalLevelRepository;
