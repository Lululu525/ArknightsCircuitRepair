class ModalManager {
  open(id) {
    document.getElementById(id)?.classList.remove('hide');
  }

  close(id) {
    document.getElementById(id)?.classList.add('hide');
  }

  openLogout(infoText) {
    const info = document.getElementById('logoutConfirmInfo');
    if (info) info.textContent = infoText || '';
    this.open('logoutConfirmModal');
  }

  closeLogout() {
    this.close('logoutConfirmModal');
  }

  openImport() {
    this.open('startImportModal');
  }

  closeImport() {
    this.close('startImportModal');
  }

  bind() {
    document.getElementById('logoutConfirmNoBtn')?.addEventListener('click', (event) => {
      event.preventDefault();
      this.closeLogout();
    });

    document.getElementById('logoutConfirmYesBtn')?.addEventListener('click', (event) => {
      event.preventDefault();
      window.app?.authManager?.logout();
    });

    document.getElementById('logoutConfirmModal')?.addEventListener('click', (event) => {
      if (event.target?.id === 'logoutConfirmModal') this.closeLogout();
    });

    document.getElementById('startImportCloseBtn')?.addEventListener('click', () => this.closeImport());
    document.getElementById('startImportModal')?.addEventListener('click', (event) => {
      if (event.target?.id === 'startImportModal') this.closeImport();
    });
  }
}

window.ModalManager = ModalManager;
