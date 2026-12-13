const { app, BrowserWindow, session, ipcMain, shell } = require('electron');
const path = require('path');
const updater = require('./updater');

let mainWin = null;
let pendingAsset = null;

function sendUpdateStatus(payload) {
  if (mainWin && !mainWin.isDestroyed()) {
    mainWin.webContents.send('update-status', payload);
  }
}

async function runUpdateCheck(silent = false) {
  if (!silent) {
    sendUpdateStatus({ state: 'checking', message: 'Suche nach Updates...' });
  }
  try {
    const res = await updater.checkForUpdates(app.getVersion());
    if (res.available && res.asset) {
      pendingAsset = res.asset;
      sendUpdateStatus({
        state: 'available',
        version: res.latestVersion,
        message: `Neue Version v${res.latestVersion} verfügbar!`
      });
    } else {
      pendingAsset = null;
      if (!silent) {
        sendUpdateStatus({
          state: 'up-to-date',
          message: `Aktuell (v${app.getVersion()})`
        });
      }
    }
  } catch (err) {
    if (silent) return;
    const raw = (err && err.message) ? err.message : String(err || 'Unbekannter Fehler');
    const isPrivateOrMissing = /404|401|403/i.test(raw);
    sendUpdateStatus({
      state: 'error',
      message: isPrivateOrMissing
        ? 'Auto-Update nicht erreichbar (Repo privat oder kein Release) – nutze „GitHub Releases“.'
        : `Update-Fehler: ${raw}`
    });
  }
}

async function runDownloadAndInstall() {
  if (!pendingAsset) return;
  try {
    await updater.downloadAndInstall(
      pendingAsset,
      (pct) => {
        sendUpdateStatus({
          state: 'downloading',
          percent: pct,
          message: `Lade Update... ${pct}%`
        });
      },
      app
    );
  } catch (err) {
    const raw = (err && err.message) ? err.message : String(err || 'Unbekannter Fehler');
    sendUpdateStatus({ state: 'error', message: `Download fehlgeschlagen: ${raw}` });
  }
}

function setupUpdater() {
  ipcMain.handle('app:get-version', () => app.getVersion());
  ipcMain.handle('update:check', () => runUpdateCheck(false));
  ipcMain.handle('update:download', () => runDownloadAndInstall());
  ipcMain.handle('update:install', () => runDownloadAndInstall());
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
      setTimeout(() => runUpdateCheck(true), 4000);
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
