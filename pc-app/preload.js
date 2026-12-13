const { contextBridge } = require('electron');

contextBridge.exposeInMainWorld('yizhanStudio', {
  version: '1.0.0'
});
