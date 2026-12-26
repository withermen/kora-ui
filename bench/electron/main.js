const {app,BrowserWindow}=require("electron");
let win;
app.whenReady().then(()=>{
 win=new BrowserWindow({x:0,y:0,width:800,height:500,frame:false,backgroundColor:"#151523",webPreferences:{nodeIntegration:false,contextIsolation:true,sandbox:true}});
 win.loadFile(process.env.CATALOG?"catalog.html":"index.html");
});
app.on("window-all-closed",()=>app.quit());
