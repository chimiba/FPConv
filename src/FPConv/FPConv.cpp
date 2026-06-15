// General c++ library for manipulating streams
#include <exception>
#include <iostream>
#include <sstream>

/* Header of libraries to manipulate multiprecision numbers
   There will be used in the emulate function to manipulate arbitrary large
   entries */
#include "flopoco/InterfacedOperator.hpp"
#include "flopoco/UserInterface.hpp"
#include "flopoco/report.hpp"
#include "mpfr.h"

// include the header of the Operator
#include "/home/chimi/flopoco/code/VHDLOperators/include/flopoco/FPConv/FPConv.hpp"

using namespace std;
namespace flopoco
{

/* Filling the different fields that are used to 
	*/
template <>
const OperatorDescription<FPConv> op_descriptor<FPConv>{
  /*Name:         */ "FPConv",
  /*Description:  */ "An heavily commented example operator to start with FloPoCo.",
  /*Category:     */ "Miscellaneous",  //from the list defined in UserInterface.cpp
  /*See also:     */ "",
  // Now comes the parameter description string.
  // Respect its syntax because it will be used to generate the parser and the docs
  // Syntax is: a semicolon-separated list of parameterDescription;
  // where parameterDescription is parameterName (parameterType)[=defaultValue]: parameterDescriptionString
  "param0(int)=16: A first parameter, here used as the input size; \
         param1(int): A second parameter, here used as the output size",
  // More documentation for the HTML pages. If you want to link to your blog, it is here.
  "Feel free to experiment with its code, it will not break anything in FloPoCo. <br> Also see the developper manual in the doc/ directory of "
  "FloPoCo.",
};


FPConv::FPConv(OperatorPtr parentOp, Target* target, int wEIn, int wFIn, int wEOut, int wFOut)
    : Operator(parentOp, target), wEIn_(wEIn), wFIn_(wFIn), wEOut_(wEOut), wFOut_(wFOut)
{

    useNumericStd();

    
    ostringstream name;
    name << "FPConv_" << wEIn << "_" << wFIn << "_to_" << wEOut << "_" << wFOut ;
    setNameWithFreqAndUID(name.str());

    // Copyright
    setCopyrightString("HACHIMI IETR");



    addInput("X", wEIn +wFIn +3 );
    addOutput("R",wEOut, wEOut +3);




    int expExtW   = max(wEIn, wEOut) + 2;
    long biasIn   = (1L << (wEIn  - 1)) - 1;
    long biasOut  = (1L << (wEOut - 1)) - 1;
    long diffBias = biasOut - biasIn;
    long maxExpOut = (1L << wEOut) - 1;



    vhdl << declare("X_exn",  2)    << " <= X(" << wEIn+wFIn+2 << " downto " << wEIn+wFIn+1 << ");\n";
    vhdl << declare("X_sign", 1)    << " <= X(" << wEIn+wFIn   << " downto " << wEIn+wFIn   << ");\n";
    vhdl << declare("X_exp",  wEIn) << " <= X(" << wEIn+wFIn-1 << " downto " << wFIn        << ");\n";
    vhdl << declare("X_frac", wFIn) << " <= X(" << wFIn-1      << " downto 0);\n";


    int padW = expExtW - wEIn;
    vhdl << declare("X_exp_ext", expExtW)
        << " <= \"" << string(padW, '0') << "\" & X_exp;\n";


    vhdl << declare("Y_exp_signed", expExtW)
             << " <= std_logic_vector("
             << "signed(X_exp_ext) + to_signed(" << diffBias << ", " << expExtW << "));\n";

    
    vhdl << declare("underflow")
             << " <= Y_exp_signed(" << expExtW - 1 << ");\n";


    vhdl << declare("overflow")
             << " <= '1' when (underflow = '0' and signed(Y_exp_signed) > to_signed("
             << maxExpOut << ", " << expExtW << ")) "
             << "else '0';\n";

             

    vhdl << declare("Y_exp", wEOut)
             << " <= Y_exp_signed(" << wEOut - 1 << " downto 0);\n";


    
    if (wFOut == wFIn) {
            vhdl << declare("Y_frac", wFOut) << " <= X_frac;\n";
        } else if (wFOut > wFIn) {
            vhdl << declare("Y_frac", wFOut)
                 << " <= X_frac & \"" << string(wFOut - wFIn, '0') << "\";\n";
        } else {
            vhdl << declare("Y_frac", wFOut)
                 << " <= X_frac(" << wFIn - 1 << " downto " << wFIn - wFOut << ");\n";
        }

    
    vhdl << declare("Y_exn", 2)
             << " <= \"00\" when (X_exn = \"01\" and underflow = '1') else "
             << "\"10\" when (X_exn = \"01\" and overflow = '1') else "
             << "X_exn;\n";
    
             
    vhdl << "R <= Y_exn & X_sign & Y_exp & Y_frac;\n";


    

    addFullComment("End of vhdl generation");  // this will be a large, centered comment in the VHDL
};


void FPConv::emulate(TestCase* tc)
{
   
}

 void FPConv::registerFactory()
    {
        static OperatorFactory factory(
            "CONV",
            "Convertisseur entre deux formats virgule flottante FloPoCo",
            "Conversions", "",
            "wEIn(int): largeur exposant entree; "
            "wFIn(int): largeur fraction entree; "
            "wEOut(int): largeur exposant sortie; "
            "wFOut(int): largeur fraction sortie",
            "",
            FPConv::parseArguments, nullptr
        );
        FactoryRegistry::getFactoryRegistry().registerFactory(factory, false);
    }

    OperatorPtr FPConv::parseArguments(OperatorPtr parentOp, Target* target,
                                      vector<string>& args, UserInterface& ui)
    {
        int wEIn, wFIn, wEOut, wFOut;
        ui.parseInt(args, "wEIn",  &wEIn);
        ui.parseInt(args, "wFIn",  &wFIn);
        ui.parseInt(args, "wEOut", &wEOut);
        ui.parseInt(args, "wFOut", &wFOut);
        return new FPConv(parentOp, target, wEIn, wFIn, wEOut, wFOut);
    }

} // namespace flopoco