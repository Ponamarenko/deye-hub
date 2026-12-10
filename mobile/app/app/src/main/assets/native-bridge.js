(function(){
  if(!window.Shell) return;
  function call(method,args){
    try { return window.Shell.call(method, JSON.stringify(args||[])); }
    catch(e){ return null; }
  }
  window.Native = new Proxy({}, {
    get: function(target, prop){
      if(typeof prop !== 'string') return undefined;
      return function(){ return call(prop, Array.prototype.slice.call(arguments)); };
    }
  });
})();
