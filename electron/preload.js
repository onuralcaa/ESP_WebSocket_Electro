// Preload boş - güvenlik için contextIsolation açık
const { contextBridge } = require('electron');

contextBridge.exposeInMainWorld('electronAPI', {
  // ileride IPC gerekiyorsa buraya ekleyin
});
