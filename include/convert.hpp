#pragma once

#include <string>
#include <vector>

#include <mockturtle/networks/aig.hpp>

extern "C" {
#include "abc.h"
#include "ioAbc.h"
}

struct MockAigWithNames
{
  mockturtle::aig_network aig;
  std::vector<std::string> pi_names;
  std::vector<std::string> po_names;
};

/**
 * @brief Read a logic file via ABC and optionally strash it.
 * @param filename Input file path (.blif/.aig/.aiger/.v ...)
 * @param force_strash Convert to strashed AIG when true
 * @return Abc_Ntk_t* caller owns and must call Abc_NtkDelete
 * @throws std::runtime_error on failure
 */
pabc::Abc_Ntk_t* AbcReadNetworkOrThrow( const std::string& filename, bool force_strash = true );

/**
 * @brief Convert ABC strash AIG network to mockturtle aig_network.
 * @throws std::runtime_error on failure
 */
MockAigWithNames AbcToMockAig( pabc::Abc_Ntk_t* pNtk );

/**
 * @brief Convert mockturtle aig_network back to ABC strash AIG network.
 * @param aig       Input mockturtle AIG
 * @param pi_names  PI names; if size mismatch, fallback names are used for missing
 * @param po_names  PO names; if size mismatch, fallback names are used for missing
 * @return Abc_Ntk_t* caller owns and must call Abc_NtkDelete
 */
pabc::Abc_Ntk_t* MockAigToAbcNtk( const mockturtle::aig_network& aig,
                            const std::vector<std::string>& pi_names,
                            const std::vector<std::string>& po_names );