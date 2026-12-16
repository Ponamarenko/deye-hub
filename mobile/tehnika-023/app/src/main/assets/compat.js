/* Small platform polyfills for older Android WebView. No network or native bridge. */
(function(){'use strict';
if(!Object.fromEntries)Object.fromEntries=function(entries){var out={};Array.from(entries).forEach(function(row){out[row[0]]=row[1];});return out;};
if(!Array.prototype.flatMap)Object.defineProperty(Array.prototype,'flatMap',{value:function(fn,ctx){return this.reduce(function(a,v,i){return a.concat(fn.call(ctx,v,i,this));}.bind(this),[]);},configurable:true,writable:true});
if(!Element.prototype.toggleAttribute)Element.prototype.toggleAttribute=function(name,force){var on=force===undefined?!this.hasAttribute(name):!!force;if(on)this.setAttribute(name,'');else this.removeAttribute(name);return on;};
if(!Element.prototype.replaceChildren)Element.prototype.replaceChildren=function(){while(this.firstChild)this.removeChild(this.firstChild);for(var i=0;i<arguments.length;i++)this.append(arguments[i]);};
})();
