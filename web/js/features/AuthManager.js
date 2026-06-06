class AuthManager {
  constructor(modalManager, eventBinder) {
    this.modalManager = modalManager;
    this.eventBinder = eventBinder;
  }

  init() {
    window.handleUserButtonUltimate = this.handleUserButton.bind(this);

    const userButton = document.getElementById('userBtn');
    this.eventBinder.replaceAndBind(userButton, 'oopAuthButton', 'click', (event) => {
      event.preventDefault();
      this.handleUserButton();
    });
  }

  getCurrentUser() {
    return typeof getCurrentUser === 'function' ? getCurrentUser() : null;
  }

  handleUserButton() {
    const user = this.getCurrentUser();

    if (!user) {
      if (typeof openLogin === 'function') openLogin();
      return;
    }

    const username = (typeof currentUserName !== 'undefined' && currentUserName)
      ? currentUserName
      : 'User';

    this.modalManager.openLogout(
      `目前登入使用者：${username}\n正式進度：${user.formalCompleted || 0}/10`
    );
  }

  logout() {
    try {
      currentUserName = '';
      localStorage.removeItem(CURRENT_USER_KEY);
    } catch (e) {}

    this.modalManager.closeLogout();

    try { updateLoginUIUltimate?.(); } catch (e) {}
    try { updateLoginUI?.(); } catch (e) {}
    try { updateFormalSolveButtonUIUltimate?.(); } catch (e) {}
    try { setStatus?.('已登出'); } catch (e) {}
  }
}

window.AuthManager = AuthManager;
