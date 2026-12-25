import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.pcode.*;
import java.io.*; import java.util.*;
public class Atlas extends GhidraScript {
  Map<String,DataType> st=new HashMap<>();
  DataType ty(String s){
    if(s.endsWith("*")) return new PointerDataType(st.getOrDefault(s.substring(0,s.length()-1), VoidDataType.dataType));
    switch(s){case "float":return FloatDataType.dataType;case "double":return DoubleDataType.dataType;case "int":return IntegerDataType.dataType;case "short":return ShortDataType.dataType;
      case "char":return CharDataType.dataType;case "bool":return BooleanDataType.dataType;case "void":return VoidDataType.dataType;case "uint":return UnsignedIntegerDataType.dataType;}
    return LongLongDataType.dataType; }
  Function fn(Address a) throws Exception {
    Function f=getFunctionAt(a);
    if(f==null){ new DisassembleCommand(a,null,true).applyTo(currentProgram,monitor); new CreateFunctionCmd(a).applyTo(currentProgram,monitor); f=getFunctionAt(a);}
    return f; }
  public void run() throws Exception {
    String[] a=getScriptArgs(); // setup.txt list.txt out.c
    for(MemoryBlock b:currentProgram.getMemory().getBlocks()) if(b.contains(toAddr(0x142600000L))||b.getName().startsWith(".rdata")) b.setWrite(false);
    BufferedReader r=new BufferedReader(new FileReader(a[0])); String l; int bad=0,n=0;
    while((l=r.readLine())!=null){ String[] p=l.split("\\|",-1);
      try{
      if(p[0].equals("S")){ // S|name|size|off:type:field;...
        StructureDataType s=new StructureDataType(p[1],Integer.parseInt(p[2]));
        for(String q:p[3].split(";")){ if(q.isEmpty())continue; String[] z=q.split(":"); DataType t=ty(z[1]); s.replaceAtOffset(Integer.parseInt(z[0]),t,t.getLength(),z[2],null);}
        st.put(p[1],currentProgram.getDataTypeManager().addDataType(s,DataTypeConflictHandler.REPLACE_HANDLER));
      } else if(p[0].equals("F")){ // F|addr|name|ret|types
        Function f=fn(toAddr(p[1])); if(f==null){bad++;continue;}
        List<Variable> ps=new ArrayList<>(); int k=1; if(!p[4].isEmpty()) for(String t:p[4].split(",")) ps.add(new ParameterImpl("p"+(k++),ty(t),currentProgram));
        f.updateFunction("__fastcall",new ReturnParameterImpl(ty(p[3]),currentProgram),ps,Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,true,SourceType.USER_DEFINED);
        if(!p[2].isEmpty()) f.setName(p[2],SourceType.USER_DEFINED); n++;
      } else if(p[0].equals("C")){ // C|func|site|struct
        Function f=fn(toAddr(p[1])); if(f==null){bad++;continue;}
        FunctionDefinitionDataType d=new FunctionDefinitionDataType("get_"+p[3]); d.setReturnType(ty(p[3]+"*"));
        d.setArguments(new ParameterDefinition[]{new ParameterDefinitionImpl("c",LongLongDataType.dataType,null),new ParameterDefinitionImpl("i",IntegerDataType.dataType,null)});
        d.setCallingConvention("__fastcall");
        HighFunctionDBUtil.writeOverride(f,toAddr(p[2]),d);
      } }catch(Exception e){ bad++; if(bad<8) println("ERROR "+l.substring(0,Math.min(90,l.length()))+" "+e); }
    }
    println("SETUP n="+n+" bad="+bad);
    if(a.length<3) return;
    DecompInterface di=new DecompInterface(); di.openProgram(currentProgram); PrintWriter w=new PrintWriter(new FileWriter(a[2]));
    r=new BufferedReader(new FileReader(a[1]));
    while((l=r.readLine())!=null){ if(l.isEmpty()) continue; Address s=toAddr(l.trim()); Function f=fn(s);
      if(f==null){w.println("NOFUNC "+l);continue;}
      DecompileResults x=di.decompileFunction(f,240,monitor);
      w.println("==== "+l.trim()+" "+f.getName()); w.println(x.decompileCompleted()?x.getDecompiledFunction().getC():"FAILED "+x.getErrorMessage()); w.flush(); }
    w.close();
  }
}
