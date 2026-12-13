const { app, BrowserWindow, session, ipcMain, shell } = require('electron');
const path = require('path');
const { autoUpdater } = require('electron-updater');

let mainWin = null;

function sendUpdateStatus(payload) {
  if (mainWin && !mainWin.isDestroyed()) {
    mainWin.webContents.send('update-status', payload);
  }
}

function setupUpdater() {
  autoUpdater.autoDownload = false;
  autoUpdater.autoInstallOnAppQuit = true;

  autoUpdater.on('checking-for-update', () => {
    sendUpdateStatus({ state: 'checking', message: 'Suche nach Updates...' });
  });

  autoUpdater.on('update-available', (info) => {
    sendUpdateStatus({
      state: 'available',
      version: info.version,
      message: `Neue Version v${info.version} verfügbar!`
    });
  });

  autoUpdater.on('update-not-available', () => {
    sendUpdateStatus({
      state: 'up-to-date',
      message: `Aktuell (v${app.getVersion()})`
    });
  });

  autoUpdater.on('download-progress', (p) => {
    const pct = Math.round(p.percent || 0);
    sendUpdateStatus({
      state: 'downloading',
      percent: pct,
      message: `Lade Update... ${pct}%`
    });
  });

  autoUpdater.on('update-downloaded', (info) => {
    sendUpdateStatus({
      state: 'downloaded',
      version: info.version,
      message: `v${info.version} geladen – bereit zur Installation`
    });
  });

  autoUpdater.on('error', (err) => {
    const raw = (err && err.message) ? err.message : String(err || 'Unbekannter Fehler');
    const isPrivateOrMissing = /404|401|403|ERR_HTTP_RESPONSE_CODE_FAILURE|latest\.yml/i.test(raw);
    sendUpdateStatus({
      state: 'error',
      message: isPrivateOrMissing
        ? 'Auto-Update nicht erreichbar (Repo privat oder kein Release) – nutze „GitHub Releases“.'
        : `Update-Fehler: ${raw}`
    });
  });

  ipcMain.handle('app:get-version', () => app.getVersion());

  ipcMain.handle('update:check', async () => {
    try {
      await autoUpdater.checkForUpdates();
    } catch (err) {
      const raw = (err && err.message) ? err.message : String(err || 'Unbekannter Fehler');
      sendUpdateStatus({ state: 'error', message: `Update-Prüfung fehlgeschlagen: ${raw}` });
    }
  });

  ipcMain.handle('update:download', async () => {
    try {
      await autoUpdater.downloadUpdate();
    } catch (err) {
      const raw = (err && err.message) ? err.message : String(err || 'Unbekannter Fehler');
      sendUpdateStatus({ state: 'error', message: `Download fehlgeschlagen: ${raw}` });
    }
  });

  ipcMain.handle('update:install', () => {
    autoUpdater.quitAndInstall(false, true);
  });

  ipcMain.handle('update:open-releases', () => {
    shell.openExternal('https://github.com/Daddelgreis74/yizhan-4k-firmware/releases');
  });
}

function createWindow() {
  session.defaultSession.setPermissionRequestHandler((_webContents, permission, callback) => {
    if (permission === 'media' || permission === 'fullscreen') {
      return callback(true);
    }
    return callback(false);
  });

  mainWin = new BrowserWindow({
    width: 1440,
    height: 900,
    minWidth: 1024,
    minHeight: 700,
    backgroundColor: '#0b1120',
    icon: path.join(__dirname, 'assets', 'icon.png'),
    title: `YIZHAN 4K Studio v${app.getVersion()}`,
    autoHideMenuBar: true,
    webPreferences: {
      preload: path.join(__dirname, 'preload.js'),
      contextIsolation: true,
      nodeIntegration: false
    }
  });

  mainWin.loadFile(path.join(__dirname, 'renderer', 'index.html'));

  mainWin.webContents.once('did-finish-load', () => {
    if (app.isPackaged) {
      setTimeout(() => {
        autoUpdater.checkForUpdates().catch(() => {});
      }, 4000);
    }
  });
}

app.commandLine.appendSwitch('ignore-gpu-blocklist');
app.commandLine.appendSwitch('enable-gpu-rasterization');
app.commandLine.appendSwitch('enable-zero-copy');

app.whenReady().then(() => {
  setupUpdater();
  createWindow();
  app.on('activate', () => {
    if (BrowserWindow.getAllWindows().length === 0) createWindow();
  });
});

app.on('window-all-closed', () => {
  if (process.platform !== 'darwin') app.quit();
});
