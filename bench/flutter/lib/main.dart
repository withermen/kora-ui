import 'package:flutter/widgets.dart';
import 'package:flutter/services.dart';
void main()=>runApp(const Directionality(textDirection:TextDirection.ltr,child:Note()));
class Note extends StatefulWidget {
  const Note({super.key});
  @override State<Note> createState()=>NoteState();
}
class NoteState extends State<Note> {
  String text='';
  @override Widget build(BuildContext context)=>Focus(autofocus:true,onKeyEvent:(_,event){
    if(event is! KeyDownEvent)return KeyEventResult.ignored;
    final k=event.logicalKey;
    if(k==LogicalKeyboardKey.escape){SystemNavigator.pop();return KeyEventResult.handled;}
    final c=event.character??'';
    if(k==LogicalKeyboardKey.backspace && text.isNotEmpty){
      setState(()=>text=text.substring(0,text.length-1));
    } else if(RegExp(r'^[a-z ]$').hasMatch(c)&&text.length<48){
      setState(()=>text+=c);
    }
    return KeyEventResult.handled;
  }, child:ColoredBox(color:const Color(0xff151523),child:Stack(fit:StackFit.expand,children:[
    const Positioned(left:40,top:36,child:Text('Notlar',style:TextStyle(fontSize:26,color:Color(0xffffffff),fontWeight:FontWeight.bold))),
    Positioned(left:36,top:96,width:728,height:368,child:DecoratedBox(decoration:BoxDecoration(color:const Color(0xff262636),borderRadius:BorderRadius.circular(18)),child:Padding(padding:const EdgeInsets.all(24),child:Text(text,style:const TextStyle(fontSize:18,color:Color(0xffffffff)))))),
    Positioned(left:664,top:42,width:100,height:20,child:DecoratedBox(decoration:BoxDecoration(color:Color(text.length.isEven?0xffb89afa:0xff48ccac),borderRadius:BorderRadius.circular(10))))
  ])));
}
