#include "convert.hpp"

#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <unordered_map>

#include <mockturtle/algorithms/cleanup.hpp>
#include <mockturtle/views/names_view.hpp>

using namespace mockturtle;

static inline std::string safe_name( pabc::Abc_Obj_t* pObj, const std::string& fallback )
{
  const char* n = pabc::Abc_ObjName( pObj );
  if ( n && n[0] ) return std::string( n );
  return fallback;
}

pabc::Abc_Ntk_t* AbcReadNetworkOrThrow( const std::string& filename, bool force_strash )
{
  auto ft = pabc::Io_ReadFileType( const_cast<char*>( filename.c_str() ) );
  pabc::Abc_Ntk_t* pNtk = pabc::Io_Read( const_cast<char*>( filename.c_str() ), ft, 1, 0 );

  if ( !pNtk )
    throw std::runtime_error( "AbcReadNetworkOrThrow: failed to read " + filename );

  if ( force_strash && !pabc::Abc_NtkIsStrash( pNtk ) )
  {
    pabc::Abc_Ntk_t* pStrash = pabc::Abc_NtkStrash( pNtk, 0, 1, 0 );
    pabc::Abc_NtkDelete( pNtk );
    pNtk = pStrash;

    if ( !pNtk )
      throw std::runtime_error( "AbcReadNetworkOrThrow: strash failed for " + filename );
  }

  return pNtk; // caller owns
}

MockAigWithNames AbcToMockAig( pabc::Abc_Ntk_t* pNtk )
{
  std::printf("[RunMockturtle] stats: PI=%d PO=%d ANDs=%d\n",
              pNtk ? pabc::Abc_NtkPiNum( pNtk ) : -1,
              pNtk ? pabc::Abc_NtkPoNum( pNtk ) : -1,
              pNtk ? pabc::Abc_NtkNodeNum( pNtk ) : -1);
  std::fflush( stdout );

  if ( !pNtk )
    throw std::runtime_error( "AbcToMockAig: null network" );
  if ( !pabc::Abc_NtkIsStrash( pNtk ) )
    throw std::runtime_error( "AbcToMockAig: input network is not strash AIG" );

  MockAigWithNames out;
  names_view<aig_network> naig{ out.aig };

  std::unordered_map<int, aig_network::signal> sig_map;
  sig_map.reserve( pabc::Abc_NtkObjNumMax( pNtk ) + 16 );

  auto c1 = naig.get_constant( true );
  (void)naig.get_constant( false );

  if ( pabc::Abc_Obj_t* pConst1 = pabc::Abc_AigConst1( pNtk ) )
    sig_map[pConst1->Id] = c1;

  int i = 0;
  pabc::Abc_Obj_t* pPi = nullptr;
  Abc_NtkForEachPi( pNtk, pPi, i )
  {
    auto s = naig.create_pi();
    std::string n = safe_name( pPi, "pi_" + std::to_string( i ) );
    naig.set_name( s, n );
    out.pi_names.push_back( n );
    sig_map[pPi->Id] = s;
  }

  int k = 0;
  pabc::Abc_Obj_t* pNode = nullptr;
  Abc_NtkForEachNode( pNtk, pNode, k )
  {
    pabc::Abc_Obj_t* pF0 = pabc::Abc_ObjFanin0( pNode );
    pabc::Abc_Obj_t* pF1 = pabc::Abc_ObjFanin1( pNode );
    if ( !pF0 || !pF1 )
      throw std::runtime_error( "AbcToMockAig: node fanin missing, id=" + std::to_string( pNode->Id ) );

    auto it0 = sig_map.find( pF0->Id );
    auto it1 = sig_map.find( pF1->Id );
    if ( it0 == sig_map.end() || it1 == sig_map.end() )
      throw std::runtime_error( "AbcToMockAig: fanin not mapped, node id=" + std::to_string( pNode->Id ) );

    auto s0 = it0->second;
    auto s1 = it1->second;
    if ( pabc::Abc_ObjFaninC0( pNode ) ) s0 = !s0;
    if ( pabc::Abc_ObjFaninC1( pNode ) ) s1 = !s1;

    sig_map[pNode->Id] = naig.create_and( s0, s1 );
  }

  int j = 0;
  pabc::Abc_Obj_t* pPo = nullptr;
  Abc_NtkForEachPo( pNtk, pPo, j )
  {
    pabc::Abc_Obj_t* pDrv = pabc::Abc_ObjFanin0( pPo );
    if ( !pDrv )
      throw std::runtime_error( "AbcToMockAig: PO driver missing, po idx=" + std::to_string( j ) );

    auto it = sig_map.find( pDrv->Id );
    if ( it == sig_map.end() )
      throw std::runtime_error( "AbcToMockAig: PO driver not mapped, po idx=" + std::to_string( j ) );

    auto s = it->second;
    if ( pabc::Abc_ObjFaninC0( pPo ) ) s = !s;

    naig.create_po( s );
    std::string n = safe_name( pPo, "po_" + std::to_string( j ) );
    naig.set_output_name( j, n );
    out.po_names.push_back( n );
  }

  out.aig = cleanup_dangling( out.aig );

std::cout << "[RunMockturtle] mockturtle read AIG: pis=" << out.aig.num_pis()<< " pos=" << out.aig.num_pos()<< " gates=" << out.aig.num_gates()<< std::endl;

  return out;
}

pabc::Abc_Ntk_t* MockAigToAbcNtk( const aig_network& aig,
                                  const std::vector<std::string>& pi_names,
                                  const std::vector<std::string>& po_names )
{
pabc::Abc_Ntk_t* pNtk = pabc::Abc_NtkAlloc( pabc::ABC_NTK_STRASH, pabc::ABC_FUNC_AIG, 1 );
  if ( !pNtk ) return nullptr;

  pNtk->pName = pabc::Extra_UtilStrsav( "mockturtle_opt" );

  std::unordered_map<aig_network::node, pabc::Abc_Obj_t*> node_map;
  node_map.reserve( aig.size() + 16 );

  auto const0_sig  = aig.get_constant( false );
  auto const0_node = aig.get_node( const0_sig );
  node_map[const0_node] = pabc::Abc_ObjNot( pabc::Abc_AigConst1( pNtk ) );

  for ( uint32_t i = 0; i < aig.num_pis(); ++i )
  {
    auto pi_node = aig.pi_at( i );
    pabc::Abc_Obj_t* pi_obj = pabc::Abc_NtkCreatePi( pNtk );

    std::string n = ( i < pi_names.size() ) ? pi_names[i] : ("pi_" + std::to_string(i));
    pabc::Abc_ObjAssignName( pi_obj, pabc::Extra_UtilStrsav( const_cast<char*>( n.c_str() ) ), nullptr );

    node_map[pi_node] = pi_obj;
  }

  bool gate_build_ok = true;
  aig.foreach_gate( [&]( auto gate_node ) {
    if ( !gate_build_ok ) return;

    pabc::Abc_Obj_t* fanins[2] = { nullptr, nullptr };
    int fin_idx = 0;

    aig.foreach_fanin( gate_node, [&]( auto fanin_signal ) {
      if ( fin_idx >= 2 ) { gate_build_ok = false; return; }

      auto fanin_node = aig.get_node( fanin_signal );
      auto it = node_map.find( fanin_node );
      if ( it == node_map.end() ) { gate_build_ok = false; return; }

      pabc::Abc_Obj_t* fin_obj = it->second;
      if ( aig.is_complemented( fanin_signal ) )
        fin_obj = pabc::Abc_ObjNot( fin_obj );

      fanins[fin_idx++] = fin_obj;
    } );

    if ( !gate_build_ok || fin_idx != 2 || !fanins[0] || !fanins[1] )
    {
      gate_build_ok = false;
      return;
    }

    pabc::Abc_Obj_t* and_obj = pabc::Abc_AigAnd( (pabc::Abc_Aig_t*)pNtk->pManFunc, fanins[0], fanins[1] );
    node_map[gate_node] = and_obj;
  } );

  if ( !gate_build_ok )
  {
    std::cerr << "[ERROR] Gate creation failed (fanin missing or >2)." << std::endl;
    pabc::Abc_NtkDelete( pNtk );
    return nullptr;
  }

  for ( uint32_t i = 0; i < aig.num_pos(); ++i )
  {
    auto po_sig  = aig.po_at( i );
    auto po_node = aig.get_node( po_sig );

    auto it = node_map.find( po_node );
    if ( it == node_map.end() )
    {
      std::cerr << "[ERROR] PO driver not found at index " << i << std::endl;
      pabc::Abc_NtkDelete( pNtk );
      return nullptr;
    }

    pabc::Abc_Obj_t* driver = it->second;
    if ( aig.is_complemented( po_sig ) )
      driver = pabc::Abc_ObjNot( driver );

    pabc::Abc_Obj_t* po_obj = pabc::Abc_NtkCreatePo( pNtk );
    std::string n = ( i < po_names.size() ) ? po_names[i] : ("po_" + std::to_string(i));
    pabc::Abc_ObjAssignName( po_obj, pabc::Extra_UtilStrsav( const_cast<char*>( n.c_str() ) ), nullptr );
    pabc::Abc_ObjAddFanin( po_obj, driver );
  }

  if ( !pabc::Abc_NtkCheck( pNtk ) )
  {
    std::cerr << "[ERROR] ABC network check failed." << std::endl;
    pabc::Abc_NtkDelete( pNtk );
    return nullptr;
  }

  return pNtk;
}