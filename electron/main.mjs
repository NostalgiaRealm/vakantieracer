// SPDX-License-Identifier: GPL-3.0-or-later
import {app,BrowserWindow,Menu,dialog,protocol,session} from 'electron';
import {createWriteStream,mkdirSync} from 'node:fs';
import {join} from 'node:path';
import {assertGameRuntime,createGameProtocolHandler} from './game-protocol.mjs';
import {APP_NAME,GAME_SCHEME,RENDERER_PREFERENCES,gamePaths,isGameNavigation,launchURL,storageIsFree,userDataPath} from './runtime.mjs';

// These privileges must be registered synchronously, before app.ready.
protocol.registerSchemesAsPrivileged([{scheme:GAME_SCHEME,privileges:{
  standard:true,secure:true,supportFetchAPI:true,stream:true,
}}]);
app.setName(APP_NAME);
try{
  const profile=userDataPath(app.getPath('appData'),process.env.VAKANTIERACER_USER_DATA);
  mkdirSync(profile,{recursive:true});app.setPath('userData',profile);app.setPath('sessionData',profile);
}catch(error){console.error(error.message);app.exit(1);}

const wine=process.platform==='win32'&&Boolean(process.env.WINECONFIGDIR||process.env.WINEPREFIX);
if(wine){
  // Under Wine, DXVK can reject DirectComposition. The fallback GPU
  // compositor can then keep displaying the old frame after a resize.
  // Composite in software while leaving WebGL on the graphics card.
  app.commandLine.appendSwitch('disable-direct-composition');
  app.commandLine.appendSwitch('disable-gpu-compositing');
  // KDE can pass Wine a journal socket that Node cannot open as a console
  // stream. Catch the lazy getter before a startup warning uses it.
  for(const name of ['stderr','stdout']){
    try{void process[name];}catch(error){
      if(error.code!=='EISDIR')throw error;
      const log=createWriteStream(join(app.getPath('userData'),name+'.log'),{flags:'a'});
      // Logging failures must not recurse through the broken console.
      log.on('error',()=>{});
      Object.defineProperty(process,name,{value:log,configurable:true,enumerable:true});
    }
  }
}

const text=(dutch,english,german)=>({nl:dutch,de:german})[app.getLocale().slice(0,2)]??english;
let mainWindow,runtimePaths;
const startURL=launchURL(process.argv);
function toggleFullscreen(){
  const window=mainWindow;
  if(!window||window.isDestroyed())return;
  if(!wine){window.setFullScreen(!window.isFullScreen());return;}
  // A native toggle can leave the page in HTML fullscreen in a small window.
  // Use the same setting as the first click, with the key/menu user gesture.
  window.webContents.executeJavaScript(
    "window.vakantieracer?.settings.set('fullscreen', !document.fullscreenElement)",true
  ).catch(error=>{if(!window.isDestroyed())console.error(error);});
}

function createWindow(paths){
  const window=new BrowserWindow({title:APP_NAME,icon:paths.icon,width:1280,height:720,
    minWidth:640,minHeight:360,backgroundColor:'#000000',show:false,
    webPreferences:{...RENDERER_PREFERENCES}});
  mainWindow=window;
  window.setMenuBarVisibility(false); // its shortcuts keep working
  window.once('ready-to-show',()=>window.show());
  window.on('close',()=>{
    window.webContents.session.flushStorageData();
    if(wine)app.releaseSingleInstanceLock(); // a new start waits in storageIsFree, see will-quit
  });
  window.on('closed',()=>{if(mainWindow===window)mainWindow=null;});
  window.on('page-title-updated',event=>event.preventDefault());
  window.webContents.setWindowOpenHandler(()=>({action:'deny'}));
  for(const event of ['will-navigate','will-redirect'])window.webContents.on(event,(event,url)=>{
    if(!isGameNavigation(url))event.preventDefault();
  });
  window.webContents.on('will-attach-webview',event=>event.preventDefault());
  window.webContents.on('before-input-event',(event,input)=>{
    if(input.type==='keyDown'&&input.key==='F11'){
      event.preventDefault();if(!input.isAutoRepeat)toggleFullscreen();
    }
  });
  window.loadURL(startURL).catch(error=>{
    dialog.showErrorBox(APP_NAME,text('Het spel kon niet worden geladen.','The game could not be loaded.','Das Spiel konnte nicht geladen werden.')+'\n'+error.message);
    window.destroy();
  });
}

// Use the selected profile for Chromium's lock too: isolated test profiles are
// independent, while a second normal launch focuses the running game.
if(!app.requestSingleInstanceLock()){
  if(wine)process.kill(process.pid,'SIGKILL');
  app.quit();
}else{
app.on('second-instance',()=>{
  if(mainWindow&&!mainWindow.isDestroyed()){
    if(mainWindow.isMinimized())mainWindow.restore();
    mainWindow.show();mainWindow.focus();
  }else if(runtimePaths){
    createWindow(runtimePaths);
  }
});
const asked=Date.now();
const free=process.platform==='win32'?storageIsFree(app.getPath('userData')):true;
app.whenReady().then(async()=>{
  if(!await free)console.error('The saved games are still in use by another program.');
  else if(Date.now()-asked>1000)console.log(`Waited ${Date.now()-asked} ms for the saved games of the program before.`);
  const paths=gamePaths({packaged:app.isPackaged,appPath:app.getAppPath(),resourcesPath:process.resourcesPath});
  await assertGameRuntime(paths);
  protocol.handle(GAME_SCHEME,await createGameProtocolHandler(paths));
  session.defaultSession.setPermissionRequestHandler((contents,permission,callback)=>{
    callback(permission==='fullscreen'&&isGameNavigation(contents?.getURL()));
  });
  session.defaultSession.setPermissionCheckHandler((contents,permission)=>
    permission==='fullscreen'&&isGameNavigation(contents?.getURL()));
  const mac=process.platform==='darwin';
  Menu.setApplicationMenu(Menu.buildFromTemplate([
    ...(mac?[{role:'appMenu',label:APP_NAME}]:[{label:text('Spel','Game','Spiel'),submenu:[{role:'quit',label:text('Stoppen','Quit','Beenden')}]}]),
    {label:text('Bewerken','Edit','Bearbeiten'),submenu:[{role:'undo'},{role:'redo'},{type:'separator'},{role:'cut'},{role:'copy'},{role:'paste'},{role:'selectAll'}]},
    {label:text('Beeld','View','Ansicht'),submenu:[{label:text('Volledig scherm','Full screen','Vollbild'),accelerator:mac?'Control+Command+F':'F11',
      ...(wine?{click:toggleFullscreen}:{role:'togglefullscreen'})}]},
    ...(mac?[{role:'windowMenu'}]:[]),
  ]));
  runtimePaths=paths;
  createWindow(paths);
  app.on('activate',()=>{if(BrowserWindow.getAllWindows().length===0)createWindow(paths);});
}).catch(error=>{
  console.error(error);
  dialog.showErrorBox(APP_NAME,text('Het spel kan niet starten.','The game cannot start.','Das Spiel kann nicht starten.')+'\n'+error.message);app.quit();
});
app.on('window-all-closed',()=>{if(process.platform!=='darwin')app.quit();});
// Under Wine Chromium's own way out can hang for good. The program then keeps the saved games for
// itself, and the next start plays on without them. So write everything, and end from outside.
if(wine)app.on('will-quit',event=>{
  event.preventDefault();
  session.defaultSession.flushStorageData();
  setTimeout(()=>process.kill(process.pid,'SIGKILL'),700);
});
}
