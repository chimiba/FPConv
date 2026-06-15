#pragma once

#include "flopoco/Operator.hpp"
#include "flopoco/UserInterface.hpp"
#include "flopoco/InterfacedOperator.hpp" // Requis pour OperatorFactory

namespace flopoco {

    class FPConv : public Operator {
    public:
        // Variables internes pour stocker la précision
        int wEIn_;
        int wFIn_;
        int wEOut_;
        int wFOut_;

        /**
         * @brief Constructeur de l'opérateur de conversion
         */
        FPConv(OperatorPtr parentOp, Target* target, int wEIn, int wFIn, int wEOut, int wFOut);

        // Destructeur
        ~FPConv() {}

        // Emulation logicielle pour valider le matériel (TestBench)
        void emulate(TestCase * tc) override;

        /**
         * @brief Enregistrement dans le dictionnaire des opérateurs de FloPoCo
         * Cette méthode permet d'appeler l'opérateur via la ligne de commande.
         */
        static void registerFactory();
        static OperatorPtr parseArguments(OperatorPtr parentOp, Target* target,
                                   vector<string>& args, UserInterface& ui);
    };

} // namespace flopoco