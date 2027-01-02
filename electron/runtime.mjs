// SPDX-License-Identifier: GPL-3.0-or-later
import {renameSync} from 'node:fs';
import path from 'node:path';

export const APP_NAME='Vakantie Racer';
export const GAME_SCHEME='vakantieracer';
export const GAME_ORIGIN='vakantieracer://game';

export function gamePaths({packaged,appPath,resourcesPath}){
  return {root:packaged?path.join(resourcesPath,'game'):path.join(appPath,'dist/web'),
    icon:path.join(appPath,'desktop/icons/icon.png')};
}

export function userDataPath(appData,override){
  if(override!==undefined){
    if(!path.isAbsolute(override))throw Error('VAKANTIERACER_USER_DATA must be an absolute directory path.');
    return path.normalize(override);
  }
  return path.join(appData,APP_NAME);
}

export function launchURL(argv){
  const query=argv.find(arg=>arg.startsWith('--game-query='));
  return GAME_ORIGIN+'/'+(query?'?'+query.slice(13):'');
}

export function isGameNavigation(value){
  try{
    const url=new URL(value);
    return url.protocol===GAME_SCHEME+':'&&url.hostname==='game'&&!url.port
      &&!url.username&&!url.password&&['/','/index.html'].includes(url.pathname);
  }catch{return false;}
}

export const RENDERER_PREFERENCES=Object.freeze({
  nodeIntegration:false,nodeIntegrationInWorker:false,nodeIntegrationInSubFrames:false,
  contextIsolation:true,sandbox:true,webSecurity:true,allowRunningInsecureContent:false,
  webviewTag:false,spellcheck:false,autoplayPolicy:'no-user-gesture-required',
});

/**
 * A program that was just closed can hold the saved games for some seconds more (seen under Wine:
 * 10 s). Chromium would then play on with an empty storage of its own and forget it afterwards.
 * Windows doesn't let anyone rename a file that is open, so that tells when it is free.
 */
export async function storageIsFree(profile,{seconds=20,rename=renameSync}={}){
  const lock=path.join(profile,'Local Storage','leveldb','LOCK');
  for(const end=Date.now()+seconds*1000;;){
    try{rename(lock,lock+'.free');rename(lock+'.free',lock);return true;}
    catch(error){
      if(error.code==='ENOENT')return true;
      if(Date.now()>=end)return false;
    }
    await new Promise(done=>{setTimeout(done,200);});
  }
}
