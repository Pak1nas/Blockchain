import unittest
from build import ROOT,test,digest
from rpc_transaction import analyze,base_bytes,metrics
from rpc_block import check

class Tests(unittest.TestCase):
    def test_merkle(self):
        test()

    def test_legacy(self):
        data=bytes.fromhex((ROOT/'legacy.hex').read_text())
        self.assertEqual(len(data),258)
        self.assertEqual(base_bytes(data),data)
        self.assertEqual(digest(data)[::-1].hex(),'afad0f767b4022d96278c2dfe6cccad1fc484e4639baa542262416887bd75e0f')

    def test_witness(self):
        tx={'hex':(ROOT/'witness.hex').read_text().strip(),'size':247,'weight':658,'vsize':165,
            'txid':'6c6e3849acf1b570db352dc08f7776e99c344a56fbb2f019e1865d1b6e044889',
            'hash':'aecb37e25954e15489e25548eb663ffdfd8a1362cac757ad62e9614453d2a577','vin':[]}
        self.assertEqual(metrics(tx)['base_size'],137)
        with self.assertRaises((ValueError,IndexError)):
            base_bytes(bytes.fromhex(tx['hex'])[:-1])

    def test_header(self):
        b={'version':536870912,'time':1537429727,'bits':format(388503969,'08x'),'nonce':31692307,
           'previousblockhash':bytes.fromhex('8980ebb11236bacc66c447d5ad961bc546c0f9cc385a08000000000000000000')[::-1].hex(),
           'merkleroot':bytes.fromhex('135e9b653aee9a70028aff2db53d4f43f4484ad52558c3ae300410b79cb6a864')[::-1].hex()}
        raw='000000208980ebb11236bacc66c447d5ad961bc546c0f9cc385a08000000000000000000135e9b653aee9a70028aff2db53d4f43f4484ad52558c3ae300410b79cb6a864df50a35ba11928171396e301'
        expected='000000000000000000143a2c56c0214236dadfd30df41d4a0345492ad6d861ec'
        result=check(b,raw,expected)
        self.assertNotEqual(result['changed_nonce_hash'],expected)
        with self.assertRaises(ValueError):
            check(b,'00'*80,expected)

    def test_payment(self):
        tx={'vin':[{'txid':'a','vout':1}],'vsize':140,'vout':[
            {'n':0,'value':'0.00000000','scriptPubKey':{'type':'nulldata'}},
            {'n':1,'value':'1','scriptPubKey':{'type':'witness_v0_keyhash','address':'B'}}]}
        prev=[{'txid':'a','vout':0,'amount':'3'},{'txid':'a','vout':1,'amount':'1.00000280'}]
        result=analyze(tx,prev,'B','-0.00000280')
        self.assertEqual(result['sat_vB'],2)
        self.assertIsNone(result['outputs'][0]['address'])
        with self.assertRaises(ValueError):
            analyze(tx,prev[:1],'B','-0.00000280')
        with self.assertRaises(ValueError):
            analyze(tx,prev,'B','-0.01')

if __name__=='__main__':
    unittest.main(verbosity=2)
