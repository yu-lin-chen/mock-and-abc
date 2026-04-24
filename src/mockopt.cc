 #include "mockopt.hpp"
 #include <iostream>
 #include <mockturtle/mockturtle.hpp>
 mockturtle::aig_network mock_optimize_xmg(const mockturtle::aig_network& aig){
      using namespace mockturtle;
        if (aig.num_pis() == 0 && aig.num_gates() == 0) {
            std::cerr << "[ERROR] Input AIG is empty!" << std::endl;
            return aig;  
        }
            exact_library_params eps;
            xmg_npn_resynthesis  resyn;
            exact_library<xmg_network>  lib(resyn,eps);
            map_params ps;
            map_stats st;
        //---------------covert aig to xmg-----------------//
        auto xmg = mockturtle::map( aig, lib, ps, &st );
    std::cout << "XMG information  :" << "PIs:   " << xmg.num_pis() << "  POs:   " << xmg.num_pos() << "  Gates: " << xmg.num_gates() << std::endl;
        //-------------resubstitution-------------------//
        mockturtle::resubstitution_params rs_ps;
        mockturtle::resubstitution_stats rs_stats;
        mockturtle::xmg_resubstitution( xmg, rs_ps, &rs_stats );
         xmg = cleanup_dangling(xmg);
         //----------------covert xmg to aig-------------------//
    std::cout << "XMG information (after) :" <<" PIs:   " << xmg.num_pis() << "  POs:   " << xmg.num_pos() << "  Gates: " << xmg.num_gates() << std::endl;
        xag_npn_resynthesis<aig_network> resyn_aig;
        const auto aig_new = node_resynthesis<aig_network>(xmg, resyn_aig);
        const auto aig_clean = cleanup_dangling(aig_new);
    std::cout << "AIG information (after) :" <<" PIs:   " << aig_clean.num_pis() << "  POs:   " << aig_clean.num_pos() << "  Gates: " << aig_clean.num_gates() << std::endl;
        return aig_clean;
   }