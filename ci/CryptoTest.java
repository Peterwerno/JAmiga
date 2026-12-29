import java.io.*;
import java.math.BigInteger;
import java.security.*;
import java.security.cert.*;
import java.security.cert.Certificate;
import java.security.interfaces.*;
import java.security.spec.*;
import java.util.*;
import javax.crypto.*;
import javax.crypto.interfaces.*;
import javax.crypto.spec.*;

/**
 * Tests javax.crypto, java.security and the keystores. The output must be the
 * same as with Sun's JDK 8 (the workflow compares them). The keys here are
 * only for this test.
 *
 * CryptoTest [part]        all, or: digest mac cipher stream password rsa dsa dh random store certificate
 * CryptoTest compare       compares with the lines of the JDK in examples.jar
 * CryptoTest write <dir>   writes keystores (for the other Java)
 * CryptoTest read <dir>    reads them
 * CryptoTest time          how fast it is
 */
public class CryptoTest {

    static final String KEY = "30820278020100300d06092a864886f70d0101010500048202623082025e02010002818100fba2d2b1fcbf1bdc0447fbad91046de4a3e42d1f97244e43a4e9a4ddebcdfe69bf745867913c"
        + "d01fc05c38ff280a952c8d5aeb3ab46e04bfd60c03a631c9db84056396a5f66f2a0f8c6972277e8c052302f92259e235769d5318aefa34a5ac72a3ddd4bf7e363969b9b1a7f0f8f4feb291"
        + "58f137e2f4719049fdd4206b30396d02030100010281810099fcbce4d09f7e83f856b88c31673d7ca2529ace6f2677826ba3d3113f20f2e47195d817a0c84f306efdc09f5c3885ab1ae19d"
        + "7b7238b54d53c64c6162ac7d58a973c89f13d28543b96a65e0b85a1242a9dd1e370b7a4371fb929bc6c83cc007f6d9c40a2743a3e1d5ee21152242ab8b1cf9517bfde01294e44e3a2099c1"
        + "3521024100fe9ce6ba549316672632fb669e8f57785fe6782b677a0197d34faf9738ecb4604b57053dbeddb2bb4ff778c5b01f60b063736eaa8e20416829290761924696c5024100fd01c5"
        + "205fca0e6c075193f9a3c18d88f54da1f71cf5dee473f74b04eb72c06b00e147ef01eb005ff38c52108959e45db2ed4d0d5853935a4351b44fc10c0289024100ab13bbc82939a78ce952ca"
        + "2f1a8d0fe5d6f2217e7089bef647cabc1dece6c71008af50db3b1af593fc5838b303f3216183813533ae49a80917d6f499afd2744d024100b71bbbd6555d4018d1272a68472b02cb3775eb"
        + "1d945921eac73f178d44f5f4eabc654f115c9afed772c580733564d89133b8e8c61ac1c9e84ec668303c6ffbb902405d9d443c726c8d9081733c85885eca73786e1b0db0bb122b7cb21854"
        + "c424cfdda5152be5fa77bf34cd4890fa30192ffe3b3c302f3861ee0f0a4b006bc49efb1a";
    static final String SERVER = "308201c93082013202014d300d06092a864886f70d01010b0500302b310b3009060355040613024445310d300b060355040a0c0454657374310d300b06035504030c04526f6f743020170d"
        + "3236313232393133323634385a180f32303531303531323133323634385a302d310b3009060355040613024445310d300b060355040a0c0454657374310f300d06035504030c0653657276"
        + "657230819f300d06092a864886f70d010101050003818d0030818902818100fba2d2b1fcbf1bdc0447fbad91046de4a3e42d1f97244e43a4e9a4ddebcdfe69bf745867913cd01fc05c38ff"
        + "280a952c8d5aeb3ab46e04bfd60c03a631c9db84056396a5f66f2a0f8c6972277e8c052302f92259e235769d5318aefa34a5ac72a3ddd4bf7e363969b9b1a7f0f8f4feb29158f137e2f471"
        + "9049fdd4206b30396d0203010001300d06092a864886f70d01010b0500038181003f08046240ae45df49baca209d8eaa9ec9ffd3959ef2c05729041e52748a0fcda2775c55eaea3e87e9eb"
        + "0f06a8c10143d3fb094eb089242238fb6a02fb4b935c62878b6833915dbcb1a83ed2a125d6a8d6be2dd2a2a29deb31caa5b2c032cc7ee62bbccb80ddd7439b0dcba0b33fcb818849ccc606"
        + "bdaa2b0867fe92ec58fe3b";
    static final String ROOT = "308202343082019da003020102021440b411d24ba5d036dc6a1abafef9f1ca468460dd300d06092a864886f70d01010b0500302b310b3009060355040613024445310d300b060355040a0c"
        + "0454657374310d300b06035504030c04526f6f743020170d3236313232393133323634385a180f32303531303832303133323634385a302b310b3009060355040613024445310d300b0603"
        + "55040a0c0454657374310d300b06035504030c04526f6f7430819f300d06092a864886f70d010101050003818d0030818902818100af6b1a990cbc5cf26a225dc82fab4cbee59d7c43b37b"
        + "9c6aa15f02d750594594e4edeed86ac4467b3d9f315f36186ef0624cae4c9ade10c499cc8864d8eeb93e17f241efb22365f6117689aeb17248a795fd80b4d14e5e989a5472194850e13737"
        + "a94842be01fd45d864da4ecec6bd0694ec5f0f6022166691987cf63efad1490203010001a3533051301d0603551d0e0416041441a4768b0af83e4816e70655cb45d81bb4a8466d301f0603"
        + "551d2304183016801441a4768b0af83e4816e70655cb45d81bb4a8466d300f0603551d130101ff040530030101ff300d06092a864886f70d01010b0500038181005655048744deb612c9d6"
        + "94e3b24317ddd62d7561b581317e300268b733005ed8a4c19e73b3d1ae0ecd6a688d6b95e03369010e6e7a2813b5b617ea34ec0aebf2ac2f495e8483a796e7c0e5b2ea26bb98e069285e28"
        + "3e4743b7f38bd774cc8e52ef804880bee05d798f5a21cea1e4bb8a15690a6fa9e1f27d855c0dae7c99fd69";
    static final String JKS = "feedfeed0000000200000002000000020004726f6f74000001a2c1fb6a330005582e35303900000238308202343082019da003020102021440b411d24ba5d036dc6a1abafef9f1ca468460"
        + "dd300d06092a864886f70d01010b0500302b310b3009060355040613024445310d300b060355040a0c0454657374310d300b06035504030c04526f6f743020170d32363132323931333236"
        + "34385a180f32303531303832303133323634385a302b310b3009060355040613024445310d300b060355040a0c0454657374310d300b06035504030c04526f6f7430819f300d06092a8648"
        + "86f70d010101050003818d0030818902818100af6b1a990cbc5cf26a225dc82fab4cbee59d7c43b37b9c6aa15f02d750594594e4edeed86ac4467b3d9f315f36186ef0624cae4c9ade10c4"
        + "99cc8864d8eeb93e17f241efb22365f6117689aeb17248a795fd80b4d14e5e989a5472194850e13737a94842be01fd45d864da4ecec6bd0694ec5f0f6022166691987cf63efad149020301"
        + "0001a3533051301d0603551d0e0416041441a4768b0af83e4816e70655cb45d81bb4a8466d301f0603551d2304183016801441a4768b0af83e4816e70655cb45d81bb4a8466d300f060355"
        + "1d130101ff040530030101ff300d06092a864886f70d01010b0500038181005655048744deb612c9d694e3b24317ddd62d7561b581317e300268b733005ed8a4c19e73b3d1ae0ecd6a688d"
        + "6b95e03369010e6e7a2813b5b617ea34ec0aebf2ac2f495e8483a796e7c0e5b2ea26bb98e069285e283e4743b7f38bd774cc8e52ef804880bee05d798f5a21cea1e4bb8a15690a6fa9e1f2"
        + "7d855c0dae7c99fd69000000010003647361000001a2c1fb699c0000010830820104300e060a2b060104012a0211010105000481f1f1d4b81b9561e28359d1685e2951f07a07daae2c0952"
        + "9e5556c86cb16c9d990124e14fa24f58466f66441dfeb55825bc48849e1d05bbde1392641a6ee866073521f43b7a6dd392f380e3badf79143957ca406a5267a64fce5ad5b7aed06df7cf8c"
        + "2ac178eaf598afd8168dbd7e9f810aabe6eb5db9c8ca9f5337a3f26c01b5737623c71c8ecd0ba11f0503bc2cc736617056b7ca2391ce293ae150f94e830e456c5cc2eefce080805b7e96c0"
        + "24ae2a732ebd0a33491a8a8869db21144f176947fcf18eefb34e9f646eedfb1c09ff77edad2f4690d8201fed18b237ade1746e21da44f2df1d0d1463fcd6c65266261b19db000000010005"
        + "582e353039000001b5308201b13082016fa00302010202045e061183300b06072a8648ce3804030500300e310c300a06035504031303447361301e170d3236313232393133323634385a17"
        + "0d3438313132333133323634385a300e310c300a060355040313034473613081f13081a806072a8648ce38040130819c024100fca682ce8e12caba26efccf7110e526db078b05edecbcd1e"
        + "b4a208f3ae1617ae01f35b91a47e6df63413c5e12ed0899bcd132acd50d99151bdc43ee737592e17021500962eddcc369cba8ebb260ee6b6a126d9346e38c50240678471b27a9cf44ee91a"
        + "49c5147db1a9aaf244f05a434d6486931d2d14271b9e35030b71fd73da179069b32e2935630e1c2062354d0da20a6c416e50be794ca4034400024100d6380a41608f608b5fa3f0008a4cd8"
        + "daa5c48f90b687cdfc20b29582f3c278a4d9df192cc98433bc8f2817933803956a4c54f1a1c54b8ec931e973f03d4a4856a321301f301d0603551d0e0416041472b38990ccec66aafed232"
        + "c27c347d1f96b90d35300b06072a8648ce3804030500032f00302c02145d541a2b787e91f1d3cc4552708a24f2a490007502142d9a864a7a5861ee199630368eaf46e141150ad4e45ce035"
        + "953911079efab5ed75dacc717bfddc98";
    static final String JCEKS = "cececece00000002000000030000000300027333000001a2c202ec73aced000573720033636f6d2e73756e2e63727970746f2e70726f76696465722e5365616c65644f626a656374466f72"
        + "4b657950726f746563746f72cd57ca59e730bb53020000787200196a617661782e63727970746f2e5365616c65644f626a6563743e363da6c3b754700200045b000d656e636f6465645061"
        + "72616d737400025b425b0010656e63727970746564436f6e74656e7471007e00024c0009706172616d73416c677400124c6a6176612f6c616e672f537472696e673b4c00077365616c416c"
        + "6771007e00037870757200025b42acf317f8060854e0020000787000000010300e0408c19ce8962d48bbe8020227107571007e000500000088bb41c63f6045880eaf235c587e2cd08b8d29"
        + "f6f6765dc82ec4287b96f3b526da5d8714de3919d98848530c198bd3b7435eb771ec29940428156abcea75245c39dc5da06496beaaf928c1f8cd8c6b661a58d70573e4d42553f66c840d18"
        + "be2ce406e7ef8323d0f3a68bb2eb9a7b11521d72c67847538994aadf9a002b3e20e61fe9056fefa6907cef740016504245576974684d4435416e64547269706c6544455374001650424557"
        + "6974684d4435416e64547269706c654445530000000300027332000001a2c202ecc0aced000573720033636f6d2e73756e2e63727970746f2e70726f76696465722e5365616c65644f626a"
        + "656374466f724b657950726f746563746f72cd57ca59e730bb53020000787200196a617661782e63727970746f2e5365616c65644f626a6563743e363da6c3b754700200045b000d656e63"
        + "6f646564506172616d737400025b425b0010656e63727970746564436f6e74656e7471007e00024c0009706172616d73416c677400124c6a6176612f6c616e672f537472696e673b4c0007"
        + "7365616c416c6771007e00037870757200025b42acf317f8060854e0020000787000000010300e0408c75a638ce7037cc3020227107571007e0005000000a03e6fd3b5cbe5ae3405ca7bd3"
        + "50f7f90349bf0c1bb2fd6c59be7c250f49e4631aee936ac2ed62c1f8aa678a2de0e55582ae7c871e2e1f84961c7e90c1a8334def8e38f11f923460334523842a8afafd5976241bb9148eef"
        + "4a521accb52753c84bde775110476a164ebb657d33a22b76e869d249d9f53dd9548a753bc2bf4774732f33e22b2ad01ee47c8f78377421bcb89788f1734ef9cb72df25d27f18ee58547400"
        + "16504245576974684d4435416e64547269706c65444553740016504245576974684d4435416e64547269706c654445530000000300027331000001a2c202ed0faced000573720033636f6d"
        + "2e73756e2e63727970746f2e70726f76696465722e5365616c65644f626a656374466f724b657950726f746563746f72cd57ca59e730bb53020000787200196a617661782e63727970746f"
        + "2e5365616c65644f626a6563743e363da6c3b754700200045b000d656e636f646564506172616d737400025b425b0010656e63727970746564436f6e74656e7471007e00024c0009706172"
        + "616d73416c677400124c6a6176612f6c616e672f537472696e673b4c00077365616c416c6771007e00037870757200025b42acf317f8060854e0020000787000000010300e0408c58234ec"
        + "21480fac020227107571007e0005000000905d430870da9732c28dc38d257c210c6323ea71a5d64798ca8b3718d4807d9df096f0d8df5a5753c5464ecb7f411abd646400050d70bcc250b9"
        + "af6594ffb5dfaab2511366471494846d8e05236e24e73eb7937c6d8fafa65b5cc3b5b058f009547b70e977cb391c0324db3039f357bb03e3cd1343f5377c66ad61db10f67574bd4b588005"
        + "2e0e01f8e054dcc739f1e998740016504245576974684d4435416e64547269706c65444553740016504245576974684d4435416e64547269706c654445539710c1bfc867b96f674e767afe"
        + "1847fcd583bfb7";
    static final String OLD = "3082085b0201033082082206092a864886f70d010701a08208130482080f3082080b308204ee06092a864886f70d010706a08204df308204db020100308204d406092a864886f70d010701"
        + "301b060a2a864886f70d010c0106300d04081d25abb0f192eac8020132808204a822e12af57712e13125f61a69b4e8b469b6a2ad88cbf22f310b5459277efd0337aca7a1aa9a6aa4f47db2"
        + "5d5441d019e9872547e6fabbd2dd9269265f19839ba4eca2c68200867b93102d682961e42a75f9b8a5e1794d26c6f7ecb83192e6ad901e50f0f3cecdf802a2532a57133d0dcae08da1bbb2"
        + "07abebffca23f87bf9633365f40b8c68dbeb9e8568dd9ef7038ad2b4c6e5c153ce0edb94c9a6157717e2dbd166e46f46ff30b101a7150133dd60b00c0b6f255d001ae9b4828784b25c633f"
        + "bd8c5cc2bc7da6247d8237c05c175648937572164862155d0807fd6946822d6b0fc68fcb938397c25127c3d8a06754ea2bef00f4a9930f60a08701fe171cba2a80503628fd3118e4333b88"
        + "7ee69937cbb3b4b680722e90d010fb713e0e1ce8a45c4ef9ed5d6142b1f283e677b7e284fd786c9b89d90ea8506ab8b040b64c61e986460fc9fe18c4bdf3dbfcdaaf809461f0e22526cb87"
        + "9dda5c812abc43b5ae6b960f1e4c4658d0e9359347989d7a5606d64c96cd904e406b78ad6843a7b7e5bfac59751cad3a90fa59929f9bc11b87a6c1adb89a092a9cddea744a491534b668a0"
        + "2663d480bca02803ccbafcf8f882d944bbb2eb5cf4aa0b3ae355c236e8639f616f0ba6d0f63e2cdc19808f2b89c956fb6ab9150247585697549a41ddbc0e2a1adae2bf91d111dc342e7243"
        + "d1fc548d54a87d722e2e04143a6cc1747bb76f798b674da88ecabc7922f81f0033d05ff3f8b3194ce233de9acf86250f88692ab377a115de4e4fc288238390c5ead5f1e621da6c8c8e90be"
        + "79b9ae34780ea8650aab643b23cebac049d7a58b07ea644ab336b42ec7f05f84d504d9b1fb775a8f353db211a99e1b920ccf0fb9d8edafed2619c96ed097000fd76652c7c0b0865c3a1891"
        + "8873f13c5e59d1cf9333851d319129591269fd50128c6d5b9374af5d7e9fe0a52888b3bc5f2da1016c566f8c0b17646caa076f990ac6ada1287a48a73dd4676acfa0e1e4d3b5b17729a572"
        + "f23002db396ef2be7574953006435ba56d420739c26c51235ee0b34334dac96563d27dc3443423bdc2845212f2a06c70f12eef55a24abadaf6cb92644cc3c6fec703d815a0484c513f192e"
        + "c68c44f9f9a69715fb812e5942e9a41c5e5c53571c5a7bd582d69165ac5004a828cc67fa2ceda23784e40ca34300dca416f6ea85734eef7b4a9de34ffe4aa2a404443a4d8704912f71b43a"
        + "cd1f71fad59680e99da8ed0ce1fc785857281adcd552bcc9067e9b6d3bb4d7505cbb5bc482f143cb83677b40a846cb9606e7c5e76ebf3449ada34d5ed70943c09aed97349101062f5c1e3b"
        + "82da1711274416c85509e96f95057f4c0525a6fec7dd840f967043a124086d302a93591b13b1ac1815839931ce9e357eea3c6504a1e63649315bd03a1aae5c4cc9fb5e35f816b2bfe69be9"
        + "3b35e9e60d438d848bcffef7811e90ccc68be53fe71390e08ea3fdcf339ea7b77984f9ca422f9775522ed9178cd469b2280e290c1691cf251cb056e06032431521195323f569f2840716de"
        + "a56f0f27e48c6e4025a1940b217d0cdbf2ecb18efe19866900ccab2dd178673e3fdc7c7c25a21b3d14c5b546476e7c1f0d62e725e2f9fbe44d1f47ff26bef5d50b1fa70cac14ce539de4c8"
        + "28ff379cc18407614d45e57966d251b50697536b0f75d699973082031506092a864886f70d010701a082030604820302308202fe308202fa060b2a864886f70d010c0a0102a08202a53082"
        + "02a1301b060a2a864886f70d010c0103300d040872de7e910bd8a1df020132048202806b6855817b5d8a45bf738840007faae3ed0c6f2579702b3ee0d59ddbeb5ec33bf52a87f645601ff2"
        + "10a8912b1b9ac788d90d2a994a0fa1e9b4d2b23f841908e1e9bdaeed0d684c7b8e7f49c7d37f670df11ef3ee2fc2fcf5370b56a1a773f205880e1e19184c130644ce90071a4942e22a59d2"
        + "bf53a966d0097cd2bd51cf56f68a722e806bc8090d95f93057ed566b08452c4be0994386848c457446da1ed44f3d09a2ab45172a75077b5db40f70fe70c55fd011e9b5fc7340ce672a7cd0"
        + "43aa993bcf57ece8a193f053ce7b0d2e6e61d8c120f6e96d9892f572c4288634ccaf667e6ecc0f04f3c4871bc72a6630a557cce3f896ae862ad85a0e1591b454136069dd6db706e183d6d7"
        + "c400065dc56603ad5114b415fdf74fb3f8d591f942d7c34dee243f777bf13604ae8ad2ab95b0228ec48b71dc67172966305836b23da0dbb8c60e8cc839853e86de20b6f42fd7d4a4d75ad3"
        + "27b8bb3c0326e0a526fa0cb654daee0c4d9c570597365d306ff1357887ba8f486c356e4db942aae8366203660d0229c4c7c183cc6a8b1ec08ca7ae7492cbd3365a60eb596b5d7fe272aae3"
        + "95389081d3d00466baff46c0c15ea552c40e407f44fb9b77bbfeb5b7cf333892be2d2bda9a24c912a0bc2e4b13a3da96eea64109499bfad2a2256e671bb3f27c073adec8ce0080cd305515"
        + "9d6c6e24923ed92fd50aa07bdf3126a627ad3c5020c801a98a04c351f0d346f2139946691249b0f0d9dede97c89a0c4a03533a76253117744d0203c1cb3b494d5c176c161caf38b7ce1a85"
        + "e9b6882ccc9ed2b216278fbf3f6a77ba8ec3d773e1e9669a2bb01a4d0d8347115887d70198798e3e341d0f91d3f0a280c152a60e1fa22bfc87834213974851197e6341aca0b505547ab787"
        + "3142301b06092a864886f70d010914310e1e0c007300650072007600650072302306092a864886f70d010915311604142e17b8bf1041ee052b19918188c5d2573597b09930303021300906"
        + "052b0e03021a050004144196dc4ee19affe3501b210a5861db0cefaa0a5c040841625c2da077d5aa020132";
    static final String NEW = "308208e9020103308208a006092a864886f70d010701a08208910482088d308208893082053106092a864886f70d010706a08205223082051e0201003082051706092a864886f70d010701"
        + "305606092a864886f70d01050d3049302806092a864886f70d01050c301b0408f16f197fc50bb9e3020132300c06082a864886f70d02090500301d060960864801650304012a04107e960a"
        + "4f11f1a15cfbf0cbdc6e5d3fb3808204b0db5e2ce1446e16c45eafb29a5ae5e71130ba4075bdbd702ee6960a7c1df9e940032e834583fe8545a4d1bb53815ded6b47b092f9594cf491722c"
        + "ed30bebb33f5177792b5bd2d3ddf65e57522f9b4244d3fad4c24a72637310e2aa465e4a4f6c7e699891ff72b6c29a662d83ac28e3b7a85ac87635e1fcec69b81f9d61303e9ba01e6b12058"
        + "a994340fe363ebeaddc27f982ea1617030701f29564a3db9836a1c4c75c7ec7c63cd8a7f806b34ab534fd9a965515b85eeb5ef1f83b3b7857dab046fbc5e6c151525bc969185f8a4cbefd7"
        + "abd3176c93ca8cda31519ba437abd27a7e21f8ddd93ecdeeeff64c903920920a54fc7e9b4a1b2638659b6cfa798820bafc62da2a7b4f70ff02406f1c97542945f9914cec19a235145edd29"
        + "c575515ec835c33508b09d83d2c50a6e52b37a0d0e5f1b7c86987d6073bd0dcce62850f84dd94c3e5ceaab77a920c649a6a7778c6c94eb19ce26dabea4c40f054055b7802d959ac4356d29"
        + "05d7e30f0137178fdf5dc30ca38c8298916bbc8521c506bcf281edf4c01cefba1593c6279557ad52fe2ad6835e3a31430f9d227d57140d88a32dbb159a5150dbd52fe9ab1071f8a3647f85"
        + "3eb234bb819955552b6c289e25d839ea9e6e75ebb25a2672d6e6133d3948fa0e8139ced1c1eaeee7bd66a78bba15450f46594fec56a2e1de9b3c976220bacf229a9711c06e5ef89e602fea"
        + "b61ab73bf1757e8325077e54f45b8707d9c5ab32c6c48fabb561885723dc4d617f1a8dac6a1452793a786d42e79d460602d929d5ccb85b8e7583232579bdab17e2d287ba0a7cbcba8da4c2"
        + "0f01ab704dede4906725a642d2d6e448fdc84d9769cace06242c05a3124a3158d1f9bed8a736a41168d58fd6de21e3726b10abd68132f3ebff971a3f748cdec7a59499e1209f9bb4425f89"
        + "7c25e17d03bf234166f199bf408d7f7a487663f070bf09da14677d0135c1515283c5a0e7402777ab24edaff3e1ab00088891428ba90b6f7ebb6d0ad7186b18ce2f36d07af720467997aa47"
        + "d78e9251197e9e9609e0066187fe991bffddb776de14c6f8398ed5703a7bc0c3de8629708e580d5ee4245f6cacf271644416af2271f4c819582e0eb86c0a01d9e291095fa9c6fa33b35236"
        + "52c3426e0466b61996ff8e796687b1255d54a72c32727a23be434c15ec82fb6a6070ea52fab93d1a1eaa4e687a64e0ae0d9a4a9a58b48f5fe046ae1f29a6bf181e67331a7e82bf513c6e10"
        + "852d1d8d43e3bba73e1d0d9291a70d3be451caa2353e532b63d509f7ab6fb4b67e5b0db51d3e746cd411ea58143656e6176c659d8127c5b5066ad339a7770c8c244289d052957a95f4e4b1"
        + "e7ae5082912a7c557b82c0b86e95ca7bc10d979e4f3387d46fa0735773a781f605f32fc901fdd20ed20377c6ebf4c86bfe1deacc7b62ca74226443700dc3ca97f430a9dc68ca4909cdd6b1"
        + "05f0ba97c3e0febe5248fb048873a2fa472741444a7034b850bdf33b6d3269c246df9784bae07a38fbd7bb1cd89f362a2dc9685125570290412f68780917f8efaa331193b16abe9025b26f"
        + "1b61470d54557a50f1afad0dde4ac01153e7be739cf070a55c813ee1abb92f02174362262c08742b8c2bc564d0ef88101d6e8ba1d134408b4a4078782931f35b32df43d34db19b48d2de22"
        + "894a81c0974cd1d9a23e6296c8610ece583082035006092a864886f70d010701a08203410482033d3082033930820335060b2a864886f70d010c0a0102a08202e0308202dc305606092a86"
        + "4886f70d01050d3049302806092a864886f70d01050c301b0408a52b8ab524258aca020132300c06082a864886f70d02090500301d060960864801650304012a0410f022eb6882c6cd7f5d"
        + "c7118016e9e247048202803b5ed1b018172dba7de244b7e7fb2d3e99dd1ec158a1f603da06de6d108f6fb99549ba17db1c3dcf906b2074afb57f4ee736d854c87147c4b652d39ebaafb414"
        + "89e35d8802ee084fc5eef29f2844f1319d3e6891c346108dbc5216832c04d7028c43de069af0b8ccd1fcb76be762a3196ff42dff9d04aa469ba7a6123871aa6cdb3bb76bcc8a9b0de2979e"
        + "3a70ad90af4b58ecc8b74963f37101dad5ccbe66fd06515c7039d9e00a27e23ec98c64910d8e27b91c0c427660698cbc89e3c63fabf9f9d8b9b9d597f41b5c998a3c82df3a03faaab5fa01"
        + "5794c64aa31b80f2297948e7d1952b75d52d62ce5a5d024ccc4b975a7e797766ae773a4670e36686857c18b6e8dedb1bc7e285c3ab9e8a61b610c7fe7fb60b4d8d5b03a4be6e7db992870b"
        + "a7f4c8e4b3263fd1ec075c8bd2800b2c4720d2379cfca0ef871765d2cca6f83ee9a841b1f8dffac927198fbfa8f42150c2ee3b87f73e6b623a72caf38c1878da0ec3b6ac6d745338978b25"
        + "1cb02013466a11a24830262b2c632b017598e0824a52694d3c3d5c90c0b64f4f2bc96ba7ce56bf4717d59cb67513aa081e9f2c9ceeb5b4dbb0814cee506b4cd1ba5b260c667fbc3fcc3c03"
        + "c6d029ca8c4bf310e12d9f0c8a1e3edb2ca14c6246365e3bf78386359b02cb07be47998195803d6625b09c9b2ba2990538694acb882c80db731a9d759dad6525c0675cda391477881dab12"
        + "688faf17883a961e74e355e136e203eb8f6f4dcbdea2d57e452c3ead1e2a18de8cf5f396af59acf3fc38cf6c9babed77ec36c2d710fb40d0601a4273df92b1babf7452f0d3e69e15b23fe3"
        + "886f17e2451fb77e888b183e68d617f5bc7cd48069c1fa0fb02ba5993301304a5c74721739d0a9b028a157924ec21301ba67a03142301b06092a864886f70d010914310e1e0c0073006500"
        + "72007600650072302306092a864886f70d010915311604142e17b8bf1041ee052b19918188c5d2573597b09930403031300d0609608648016503040201050004205bb1a0b4a9bb7bb7e0f3"
        + "e698cca310da286da861f41ad0327cbc36d03de18c8504082bb5faa3dc1794c6020132";

    // --- output ---

    static BufferedReader expected;
    static int lines, wrong;

    static void print(String s) {
        if(expected == null) { System.out.println(s); return; }
        try {
            String e = expected.readLine();
            if(!s.equals(e)) { wrong++; System.out.println("JAmiga: " + s); System.out.println("JDK:    " + e); }
            if(++lines % 50 == 0) System.out.println(lines + " lines, " + wrong + " wrong");
        } catch(IOException e) { throw new Error(e.toString()); }
    }

    static String hex(byte[] b) {
        if(b == null) return "null";
        StringBuffer s = new StringBuffer();
        for(int i = 0; i < b.length; i++) s.append(Character.forDigit(b[i] >> 4 & 15, 16)).append(Character.forDigit(b[i] & 15, 16));
        return s.toString();
    }

    static byte[] bytes(String s) {
        byte[] b = new byte[s.length() / 2];
        for(int i = 0; i < b.length; i++) b[i] = (byte)Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16);
        return b;
    }

    /** Long ones as a number */
    static String sum(byte[] b) {
        if(b == null || b.length <= 40) return hex(b);
        int n = 0;
        for(int i = 0; i < b.length; i++) n = n * 31 + b[i];
        return b.length + " bytes " + Integer.toHexString(n);
    }

    static byte[] data(int length, int start) {
        byte[] b = new byte[length];
        for(int i = 0; i < length; i++) b[i] = (byte)(start = start * 1103515245 + 12345 >>> 3);
        return b;
    }

    /** What throws an exception */
    abstract static class Try {
        abstract Object run() throws Exception;
        Try(String what) {
            String s;
            try { Object o = run(); s = o instanceof byte[] ? sum((byte[])o) : String.valueOf(o); }
            catch(Exception e) { s = e.getClass().getName(); }
            print(what + ": " + s);
        }
    }

    // --- the parts ---

    static void digest() throws Exception {
        String[] names = { "MD2", "MD5", "SHA", "SHA-1", "SHA1", "SHA-224", "SHA-256", "SHA-384", "SHA-512" };
        int[] lengths = { 0, 1, 55, 56, 63, 64, 65, 111, 112, 127, 128, 129, 300 };
        for(int n = 0; n < names.length; n++) {
            MessageDigest d = MessageDigest.getInstance(names[n]);
            print(names[n] + " " + d.getDigestLength() + " " + hex(d.digest("abc".getBytes())));
            int all = 0;
            for(int i = 0; i < lengths.length; i++) {
                byte[] b = data(lengths[i], i);
                d.update(b, 0, b.length / 3);
                if(b.length > 0) d.update(b[b.length / 3]);
                MessageDigest c = (MessageDigest)d.clone();
                d.update(b, b.length / 3, b.length - b.length / 3);
                all = all * 31 + new String(hex(d.digest())).hashCode();
                all = all * 31 + new String(hex(c.digest(b))).hashCode();
            }
            print("  " + Integer.toHexString(all));
        }
        MessageDigest d = MessageDigest.getInstance("MD5");
        DigestInputStream in = new DigestInputStream(new ByteArrayInputStream(data(200, 1)), d);
        while(in.read(new byte[70]) >= 0) { }
        DigestOutputStream out = new DigestOutputStream(new ByteArrayOutputStream(), d);
        out.write(5); out.on(false); out.write(6); out.on(true); out.write(data(9, 9));
        byte[] buf = new byte[20];
        print("stream " + d.digest(buf, 2, 18) + " " + hex(buf) + " " + MessageDigest.isEqual(buf, (byte[])buf.clone()));
        new Try("unknown") { Object run() throws Exception { return MessageDigest.getInstance("MD9"); } };
        new Try("unknown provider") { Object run() throws Exception { return MessageDigest.getInstance("MD5", "Nobody"); } };
        new Try("too short") { Object run() throws Exception { return new Integer(MessageDigest.getInstance("MD5").digest(new byte[9], 0, 9)); } };
    }

    static void mac() throws Exception {
        String[] names = { "HmacMD5", "HmacSHA1", "HmacSHA224", "HmacSHA256", "HmacSHA384", "HmacSHA512" };
        for(int n = 0; n < names.length; n++) {
            Mac m = Mac.getInstance(names[n]);
            m.init(new SecretKeySpec("Jefe".getBytes(), names[n]));
            print(names[n] + " " + m.getMacLength() + " " + hex(m.doFinal("what do ya want for nothing?".getBytes())));
            m.init(new SecretKeySpec(data(200, n), "RAW"));
            m.update(data(150, 1)); m.update((byte)3);
            Mac c = (Mac)m.clone();
            byte[] out = new byte[70];
            m.doFinal(out, 3);
            print("  " + sum(out) + " " + sum(c.doFinal(data(5, 5))) + " " + sum(m.doFinal()));
        }
        new Try("not initialized") { Object run() throws Exception { return Mac.getInstance("HmacMD5").doFinal(); } };
        new Try("no key") { Object run() throws Exception { Mac.getInstance("HmacMD5").init(null); return null; } };
        new Try("unknown") { Object run() throws Exception { return Mac.getInstance("HmacX"); } };
    }

    static byte[] run(Cipher c, byte[] in, int step) throws Exception {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        for(int i = 0; i < in.length; i += step) {
            byte[] b = c.update(in, i, Math.min(step, in.length - i));
            if(b != null) o.write(b);
        }
        o.write(c.doFinal());
        return o.toByteArray();
    }

    static void cipher() throws Exception {
        String[] algs = { "AES", "DES", "DESede", "Blowfish", "RC2" };
        String[] modes = { "ECB", "CBC", "PCBC", "CTR", "OFB", "CFB", "CFB8", "OFB16" };
        for(int a = 0; a < algs.length; a++) {
            int[] sizes = a == 0 ? new int[] { 16, 24, 32 } : a == 1 ? new int[] { 8 } : a == 2 ? new int[] { 24 } : new int[] { 7, 16 };
            for(int s = 0; s < sizes.length; s++) for(int m = 0; m < modes.length; m++) {
                if(s > 0 && m > 1) continue;
                int block = a == 0 ? 16 : 8;
                Key k = new SecretKeySpec(data(sizes[s], 77), algs[a]);
                IvParameterSpec iv = m == 0 ? null : new IvParameterSpec(data(block, 5));
                StringBuffer line = new StringBuffer(algs[a] + "/" + modes[m] + " " + 8 * sizes[s]);
                for(int p = 0; p < 2; p++) {
                    Cipher c = Cipher.getInstance(algs[a] + "/" + modes[m] + (p == 0 ? "/NoPadding" : "/PKCS5Padding"));
                    byte[] text = data(p == 0 ? 160 : 107, m);
                    c.init(Cipher.ENCRYPT_MODE, k, iv);
                    line.append(' ').append(c.getOutputSize(35));
                    byte[] e = run(c, text, 13);
                    boolean same = Arrays.equals(e, c.doFinal(text));
                    line.append(' ').append(sum(e));
                    c.init(Cipher.DECRYPT_MODE, k, iv);
                    line.append(' ').append(same).append(' ').append(Arrays.equals(text, run(c, e, 21))).append(' ').append(Arrays.equals(text, c.doFinal(e)));
                }
                print(line.toString());
            }
        }
        // examples of FIPS 197 and others
        Cipher c = Cipher.getInstance("AES/ECB/NoPadding");
        c.init(1, new SecretKeySpec(bytes("000102030405060708090a0b0c0d0e0f"), "AES"));
        print("FIPS 197 " + hex(c.doFinal(bytes("00112233445566778899aabbccddeeff"))));
        Cipher r = Cipher.getInstance("RC4");
        r.init(1, new SecretKeySpec("Secret".getBytes(), "RC4"));
        print("RC4 " + hex(r.update("Attack".getBytes())) + " " + hex(r.doFinal(" at dawn".getBytes())));
        Cipher rc2 = Cipher.getInstance("RC2/CBC/PKCS5Padding");
        rc2.init(1, new SecretKeySpec(data(16, 3), "RC2"), new RC2ParameterSpec(40, data(8, 8)));
        print("RC2 40 " + hex(rc2.doFinal(data(20, 2))) + " " + hex(rc2.getParameters().getEncoded()));
        c = Cipher.getInstance("AES");
        final Key k = new SecretKeySpec(data(16, 1), "AES");
        c.init(Cipher.WRAP_MODE, k);
        final byte[] w = c.wrap(new SecretKeySpec(data(24, 4), "DESede"));
        c.init(Cipher.UNWRAP_MODE, k);
        print("wrap " + hex(w) + " " + hex(c.unwrap(w, "DESede", Cipher.SECRET_KEY).getEncoded()));
        final Cipher cc = Cipher.getInstance("AES/CBC/PKCS5Padding");
        new Try("not initialized") { Object run() throws Exception { return cc.doFinal(new byte[16]); } };
        cc.init(Cipher.ENCRYPT_MODE, k);
        print("own iv " + cc.getIV().length + " " + cc.getParameters().getEncoded().length + " " + cc.getBlockSize() + " " + cc.getAlgorithm());
        AlgorithmParameters params = cc.getParameters();
        final byte[] e = cc.doFinal(data(30, 2));
        cc.init(Cipher.DECRYPT_MODE, k, params);
        print("  " + Arrays.equals(data(30, 2), cc.doFinal(e)));
        new Try("wrong length") { Object run() throws Exception { return cc.doFinal(new byte[17]); } };
        cc.init(Cipher.DECRYPT_MODE, k, params);
        new Try("wrong padding") { Object run() throws Exception { byte[] f = (byte[])e.clone(); f[15] ^= 64; f[14] ^= 1; return cc.doFinal(f); } };
        cc.init(Cipher.DECRYPT_MODE, k, params);
        new Try("no iv") { Object run() throws Exception { cc.init(Cipher.DECRYPT_MODE, k); return null; } };
        new Try("short key") { Object run() throws Exception { cc.init(1, new SecretKeySpec(new byte[5], "AES")); return null; } };
        new Try("short buffer") { Object run() throws Exception { cc.init(1, k); return new Integer(cc.doFinal(new byte[20], 0, 20, new byte[31])); } };
        String[] bad = { "AES/CBC", "AES/XYZ/NoPadding", "AES/CBC/Foo", "Nothing", "", "/CBC/NoPadding", "DES/CFB128/NoPadding" };
        for(int i = 0; i < bad.length; i++) { final String t = bad[i]; new Try("'" + t + "'") { Object run() throws Exception { return Cipher.getInstance(t); } }; }
        String[] gen = { "AES", "DES", "DESede", "Blowfish", "RC2", "ARCFOUR", "HmacMD5", "HmacSHA1", "HmacSHA256" };
        for(int i = 0; i < gen.length; i++) {
            SecretKey x = KeyGenerator.getInstance(gen[i]).generateKey(), y = KeyGenerator.getInstance(gen[i]).generateKey();
            print("new key " + x.getAlgorithm() + " " + x.getFormat() + " " + x.getEncoded().length + " " + x.equals(y)
                + (i == 1 ? " " + DESKeySpec.isParityAdjusted(x.getEncoded(), 0) : i == 2 ? " " + DESedeKeySpec.isParityAdjusted(x.getEncoded(), 0) : ""));
        }
        SecretKeyFactory f = SecretKeyFactory.getInstance("DES");
        SecretKey d = f.generateSecret(new DESKeySpec(data(8, 9)));
        print("DES key " + hex(d.getEncoded()) + " " + hex(((DESKeySpec)f.getKeySpec(d, DESKeySpec.class)).getKey()) + " " + DESKeySpec.isWeak(bytes("e0fee0fef1fef1fe"), 0) + " " + DESKeySpec.isWeak(d.getEncoded(), 0));
    }

    static class Secret implements Serializable { String text = "secret"; int[] numbers = { 1, 2, 3 }; }

    static void stream() throws Exception {
        Key k = new SecretKeySpec(data(16, 1), "AES");
        IvParameterSpec iv = new IvParameterSpec(data(16, 2));
        Cipher c = Cipher.getInstance("AES/CBC/PKCS5Padding");
        c.init(1, k, iv);
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        CipherOutputStream co = new CipherOutputStream(o, c);
        byte[] d = data(2000, 6);
        co.write(d[0]); co.write(d, 1, 1500); co.flush(); print("written " + o.size()); co.write(d, 1501, 499); co.close();
        print("closed " + sum(o.toByteArray()));
        c.init(2, k, iv);
        CipherInputStream ci = new CipherInputStream(new ByteArrayInputStream(o.toByteArray()), c);
        ByteArrayOutputStream back = new ByteArrayOutputStream();
        back.write(ci.read()); byte[] some = new byte[700]; int n;
        while((n = ci.read(some)) >= 0) back.write(some, 0, n);
        ci.close();
        print("read " + Arrays.equals(d, back.toByteArray()) + " " + ci.markSupported());
        c.init(1, k, iv);
        final SealedObject s = new SealedObject(new Secret(), c);
        ByteArrayOutputStream so = new ByteArrayOutputStream();
        ObjectOutputStream oo = new ObjectOutputStream(so); oo.writeObject(s); oo.close();
        SealedObject t = (SealedObject)new ObjectInputStream(new ByteArrayInputStream(so.toByteArray())).readObject();
        Secret x = (Secret)t.getObject(k);
        print("sealed " + t.getAlgorithm() + " " + x.text + " " + x.numbers[2] + " " + so.size());
        new Try("wrong key") { Object run() throws Exception { return s.getObject(new SecretKeySpec(data(16, 9), "AES")).getClass(); } };
        NullCipher nc = new NullCipher();
        print("NullCipher " + hex(nc.doFinal(data(5, 5))) + " " + nc.getBlockSize());
    }

    static void password() throws Exception {
        String[] names = { "PBEWithMD5AndDES", "PBEWithMD5AndTripleDES", "PBEWithSHA1AndDESede", "PBEWithSHA1AndRC2_40" };
        for(int i = 0; i < names.length; i++) {
            SecretKey k = SecretKeyFactory.getInstance(names[i]).generateSecret(new PBEKeySpec("Passwort".toCharArray()));
            PBEParameterSpec p = new PBEParameterSpec(data(8, 1), 20);
            Cipher c = Cipher.getInstance(names[i]);
            c.init(1, k, p);
            byte[] e = c.doFinal(data(33, 3));
            print(k.getAlgorithm() + " " + hex(k.getEncoded()) + " " + hex(e) + " " + hex(c.getParameters().getEncoded()));
            if(i == 1) continue; // the JDK has no number for it
            EncryptedPrivateKeyInfo info = new EncryptedPrivateKeyInfo(c.getParameters(), c.doFinal(bytes(KEY)));
            info = new EncryptedPrivateKeyInfo(info.getEncoded());
            c = Cipher.getInstance(names[i]);
            c.init(2, k, info.getAlgParameters());
            print("  " + info.getAlgName().equalsIgnoreCase(names[i]) + " " + sum(info.getEncoded()) + " " + hex(info.getKeySpec(c).getEncoded()).equals(KEY));
        }
        SecretKey k = SecretKeyFactory.getInstance("PBKDF2WithHmacSHA1").generateSecret(new PBEKeySpec("password".toCharArray(), "salt".getBytes(), 2, 160));
        print("PBKDF2 " + k.getFormat() + " " + hex(k.getEncoded()));
        k = SecretKeyFactory.getInstance("PBKDF2WithHmacSHA256").generateSecret(new PBEKeySpec("password".toCharArray(), "salt".getBytes(), 2, 256));
        print("PBKDF2 " + k.getFormat() + " " + hex(k.getEncoded()));
        new Try("no salt") { Object run() throws Exception { return new PBEKeySpec(new char[1], new byte[0], 1); } };
        new Try("count 0") { Object run() throws Exception { return new PBEKeySpec(new char[1], new byte[1], 0); } };
        final PBEKeySpec cleared = new PBEKeySpec(new char[3]); cleared.clearPassword();
        new Try("cleared") { Object run() throws Exception { return cleared.getPassword(); } };
    }

    static void rsa() throws Exception {
        KeyFactory f = KeyFactory.getInstance("RSA");
        final RSAPrivateCrtKey key = (RSAPrivateCrtKey)f.generatePrivate(new PKCS8EncodedKeySpec(bytes(KEY)));
        final RSAPublicKey pub = (RSAPublicKey)f.generatePublic(new RSAPublicKeySpec(key.getModulus(), key.getPublicExponent()));
        print("RSA " + key.getAlgorithm() + " " + key.getFormat() + " " + pub.getFormat() + " " + sum(pub.getEncoded()) + " " + hex(key.getEncoded()).equals(KEY) + " " + key.getPrimeP().multiply(key.getPrimeQ()).equals(pub.getModulus()));
        String[] sig = { "MD2withRSA", "MD5withRSA", "SHA1withRSA", "SHA224withRSA", "SHA256withRSA", "SHA384withRSA", "SHA512withRSA" };
        for(int i = 0; i < sig.length; i++) {
            Signature s = Signature.getInstance(sig[i]);
            s.initSign(key); s.update(data(99, i));
            byte[] b = s.sign();
            Signature v = Signature.getInstance(sig[i]);
            v.initVerify(pub); v.update(data(99, i));
            boolean ok = v.verify(b);
            v.update(data(98, i));
            print(sig[i] + " " + sum(b) + " " + ok + " " + v.verify(b));
        }
        final Signature s = Signature.getInstance("SHA1withRSA");
        new Try("not initialized") { Object run() throws Exception { return s.sign(); } };
        s.initSign(key); s.update((byte)1);
        final byte[] out = new byte[200];
        print("sign into a buffer " + s.sign(out, 10, 190) + " " + sum(out));
        s.initVerify(pub); s.update((byte)1);
        print("verify in a buffer " + s.verify(out, 10, 128));
        new Try("range") { Object run() throws Exception { s.initVerify(pub); return new Boolean(s.verify(out, 100, 128)); } };
        String[] pad = { "PKCS1Padding", "OAEPWithSHA1AndMGF1Padding", "OAEPWithSHA-256AndMGF1Padding" };
        final byte[] m = data(40, 4);
        for(int i = 0; i < pad.length; i++) {
            Cipher c = Cipher.getInstance("RSA/ECB/" + pad[i]);
            c.init(1, pub);
            byte[] e = c.doFinal(m);
            c.init(2, key);
            print(pad[i] + " " + e.length + " " + Arrays.equals(m, c.doFinal(e)));
        }
        final Cipher c = Cipher.getInstance("RSA");
        c.init(1, key);
        byte[] e = c.doFinal(m);
        c.init(2, pub);
        print("private " + sum(e) + " " + Arrays.equals(m, c.doFinal(e)));
        c.init(1, pub);
        new Try("too long") { Object run() throws Exception { return c.doFinal(data(118, 1)); } };
        c.init(2, key);
        new Try("nonsense") { Object run() throws Exception { return c.doFinal(new byte[128]); } };
        KeyPairGenerator g = KeyPairGenerator.getInstance("RSA");
        g.initialize(512);
        pair("RSA", "SHA1withRSA", g.genKeyPair());
        new Try("wrong spec") { Object run() throws Exception { return KeyFactory.getInstance("DSA").generatePrivate(new PKCS8EncodedKeySpec(bytes(KEY))); } };
    }

    static void pair(String what, String alg, KeyPair p) throws Exception {
        Signature s = Signature.getInstance(alg);
        s.initSign(p.getPrivate()); s.update(data(20, 1)); byte[] b = s.sign();
        s.initVerify(p.getPublic()); s.update(data(20, 1)); boolean ok = s.verify(b);
        s.update(data(21, 1)); boolean bad = s.verify(b);
        KeyFactory f = KeyFactory.getInstance(what);
        print("pair " + p.getPublic().getAlgorithm() + " " + (what.equals("RSA") ? ((RSAPublicKey)p.getPublic()).getModulus() : ((DSAPublicKey)p.getPublic()).getParams().getP()).bitLength()
            + " " + ok + " " + bad + " " + f.generatePublic(new X509EncodedKeySpec(p.getPublic().getEncoded())).equals(p.getPublic()) + " " + f.generatePrivate(new PKCS8EncodedKeySpec(p.getPrivate().getEncoded())).equals(p.getPrivate()));
    }

    static void dsa() throws Exception {
        KeyPairGenerator g = KeyPairGenerator.getInstance("DSA");
        g.initialize(512);
        KeyPair p = g.generateKeyPair();
        pair("DSA", "SHA1withDSA", p);
        DSAParams d = ((DSAPrivateKey)p.getPrivate()).getParams();
        print("DSA parameters " + d.getQ().toString(16) + " " + d.getG().bitLength());
        AlgorithmParameters a = AlgorithmParameters.getInstance("DSA");
        a.init(new DSAParameterSpec(d.getP(), d.getQ(), d.getG()));
        print("  " + sum(a.getEncoded()) + " " + a.getAlgorithm());
        SignedObject so = new SignedObject("signed", p.getPrivate(), Signature.getInstance("DSA"));
        print("SignedObject " + so.verify(p.getPublic(), Signature.getInstance("DSA")) + " " + so.getObject() + " " + so.getAlgorithm());
        // an example of FIPS 186-2, appendix 5
        BigInteger P = new BigInteger("8df2a494492276aa3d25759bb06869cbeac0d83afb8d0cf7cbb8324f0d7882e5d0762fc5b7210eafc2e9adac32ab7aac49693dfbf83724c2ec0736ee31c80291", 16),
            Q = new BigInteger("c773218c737ec8ee993b4f2ded30f48edace915f", 16),
            G = new BigInteger("626d027839ea0a13413163a55b4cb500299d5522956cefcb3bff10f399ce2c2e71cb9de5fa24babf58e5b79521925c9cc42e9f6f464b088cc572af53e6d78802", 16),
            Y = new BigInteger("19131871d75b1612a819f29d78d1b0d7346f7aa77bb62a859bfd6c5675da9d212d3a36ef1672ef660b8c7c255cc0ec74858fba33f44c06699630a76b030ee333", 16);
        Signature v = Signature.getInstance("SHA1withDSA");
        v.initVerify(KeyFactory.getInstance("DSA").generatePublic(new DSAPublicKeySpec(Y, P, Q, G)));
        v.update("abc".getBytes());
        print("FIPS 186 " + v.verify(bytes("302c02148bac1ab66410435cb7181f95b16ab97c92b341c0021441e2345f1f56df2458f426d155b4ba2db6dcd8c8")));
    }

    static void dh() throws Exception {
        DHParameterSpec s = new DHParameterSpec(new BigInteger("ffffffffffffffffc90fdaa22168c234c4c6628b80dc1cd129024e088a67cc74020bbea63b139b22514a08798e3404ddef9519b3cd3a431b302b0a6df25f14374fe1356d6d51c245e485b576625e7ec6f44c42e9a63a3620ffffffffffffffff", 16), BigInteger.valueOf(2));
        KeyFactory f = KeyFactory.getInstance("DH");
        KeyAgreement a = KeyAgreement.getInstance("DH");
        BigInteger x = new BigInteger(1, data(40, 1));
        a.init(f.generatePrivate(new DHPrivateKeySpec(x, s.getP(), s.getG())));
        a.doPhase(f.generatePublic(new DHPublicKeySpec(BigInteger.valueOf(2).modPow(new BigInteger(1, data(30, 2)), s.getP()), s.getP(), s.getG())), true);
        print("DH " + sum(a.generateSecret()));
        KeyPairGenerator g = KeyPairGenerator.getInstance("DiffieHellman");
        g.initialize(s);
        KeyPair[] p = { g.generateKeyPair(), g.generateKeyPair(), g.generateKeyPair() };
        String[] secret = new String[3];
        for(int i = 0; i < 3; i++) {
            KeyAgreement k = KeyAgreement.getInstance("DH");
            k.init(p[i].getPrivate());
            Key first = k.doPhase(p[(i + 1) % 3].getPublic(), false);
            // each gets it from the neighbour: here the neighbour computes it
            KeyAgreement o = KeyAgreement.getInstance("DH");
            o.init(p[(i + 1) % 3].getPrivate());
            Key next = o.doPhase(p[(i + 2) % 3].getPublic(), false);
            k.doPhase(next, true);
            secret[i] = hex(k.generateSecret());
        }
        print("three partners " + secret[0].equals(secret[1]) + " " + secret[1].equals(secret[2]) + " " + secret[0].length() + " " + p[0].getPublic().getAlgorithm() + " " + ((DHPublicKey)p[0].getPublic()).getParams().getP().equals(s.getP()));
        final Key p0 = p[0].getPrivate();
        new Try("not ready") { Object run() throws Exception { KeyAgreement k = KeyAgreement.getInstance("DH"); k.init(p0); return k.generateSecret(); } };
    }

    static void random() throws Exception {
        SecureRandom r = SecureRandom.getInstance("SHA1PRNG");
        r.setSeed("JAmiga".getBytes());
        byte[] b = new byte[33];
        r.nextBytes(b);
        print("SHA1PRNG " + hex(b) + " " + r.nextInt() + " " + r.nextInt(100) + " " + r.nextLong() + " " + r.nextBoolean());
        r.setSeed(5);
        r.nextBytes(b);
        print("  " + hex(b));
        SecureRandom x = new SecureRandom(), y = new SecureRandom();
        print("without a seed " + (x.nextLong() == y.nextLong()) + " " + SecureRandom.getSeed(5).length + " " + x.generateSeed(40).length);
        int[] n = new int[8];
        for(int i = 0; i < 800; i++) n[x.nextInt(8)]++;
        boolean even = true;
        for(int i = 0; i < 8; i++) even &= n[i] > 50 && n[i] < 160;
        print("even " + even);
    }

    static void show(String what, KeyStore s, String password) throws Exception {
        print(what + " " + s.getType().toLowerCase() + " " + s.size());
        TreeSet names = new TreeSet();
        for(Enumeration e = s.aliases(); e.hasMoreElements();) names.add(e.nextElement());
        for(Iterator i = names.iterator(); i.hasNext();) {
            String n = (String)i.next();
            String l = "  " + n + " " + s.isKeyEntry(n) + " " + s.isCertificateEntry(n);
            if(s.isKeyEntry(n)) {
                Key k = s.getKey(n, password.toCharArray());
                l += " " + k.getAlgorithm() + " " + sum(k.getEncoded());
                try { s.getKey(n, "falsch".toCharArray()); l += " wrong password"; } catch(UnrecoverableKeyException e) { }
            }
            Certificate[] c = s.getCertificateChain(n);
            l += " chain " + (c == null ? 0 : c.length);
            Certificate x = s.getCertificate(n);
            if(x != null) l += " " + sum(x.getEncoded()) + " " + n.equals(s.getCertificateAlias(x)) + " " + x.getType();
            print(l);
        }
    }

    static KeyStore load(String type, byte[] data, String password) throws Exception {
        KeyStore s = KeyStore.getInstance(type);
        s.load(data == null ? null : new ByteArrayInputStream(data), password == null ? null : password.toCharArray());
        return s;
    }

    static KeyStore make(String type) throws Exception {
        KeyStore s = load(type, null, null);
        CertificateFactory f = CertificateFactory.getInstance("X.509");
        Certificate server = f.generateCertificate(new ByteArrayInputStream(bytes(SERVER))), root = f.generateCertificate(new ByteArrayInputStream(bytes(ROOT)));
        PrivateKey k = KeyFactory.getInstance("RSA").generatePrivate(new PKCS8EncodedKeySpec(bytes(KEY)));
        s.setKeyEntry("Server", k, "geheim".toCharArray(), new Certificate[] { server, root });
        s.setCertificateEntry("Root", root);
        s.setCertificateEntry("gone", root);
        s.deleteEntry("gone");
        if(type.equals("JCEKS")) s.setKeyEntry("aes", new SecretKeySpec(data(16, 1), "AES"), "geheim".toCharArray(), null);
        return s;
    }

    static void store() throws Exception {
        print("default " + KeyStore.getDefaultType());
        show("keytool", load("JKS", bytes(JKS), "geheim"), "schluessel");
        show("keytool", load("JCEKS", bytes(JCEKS), "geheim"), "geheim");
        show("old openssl", load("PKCS12", bytes(OLD), "geheim"), "geheim");
        final String[] types = { "JKS", "JCEKS", "PKCS12" };
        for(int i = 0; i < 3; i++) {
            KeyStore s = make(types[i]);
            show("new", s, "geheim");
            ByteArrayOutputStream o = new ByteArrayOutputStream();
            s.store(o, "geheim".toCharArray());
            final byte[] b = o.toByteArray();
            show("read again", load(types[i], b, "geheim"), "geheim");
            final String t = types[i];
            new Try("wrong password") { Object run() throws Exception { return load(t, b, "falsch"); } };
            print("without a password " + load(t, b, null).size());
            b[b.length / 2] ^= 1;
            new Try("changed") { Object run() throws Exception { return load(t, b, "geheim"); } };
        }
        show("PKCS12 as JKS", load("JKS", bytes(OLD), "geheim"), "geheim");
        final KeyStore s = make("JKS");
        new Try("overwrite a key") { Object run() throws Exception { s.setCertificateEntry("server", s.getCertificate("root")); return null; } };
        new Try("secret key") { Object run() throws Exception { s.setKeyEntry("x", new SecretKeySpec(new byte[8], "DES"), "a".toCharArray(), null); return null; } };
        new Try("unknown type") { Object run() throws Exception { return KeyStore.getInstance("XYZ"); } };
        print("nobody " + s.getKey("nobody", null) + " " + s.getCertificate("nobody") + " " + s.containsAlias("ROOT"));
    }

    static void certificate() throws Exception {
        CertificateFactory f = CertificateFactory.getInstance("X.509");
        final X509Certificate server = (X509Certificate)f.generateCertificate(new ByteArrayInputStream(bytes(SERVER))), root = (X509Certificate)f.generateCertificate(new ByteArrayInputStream(bytes(ROOT)));
        print(server.getSubjectX500Principal().getName() + " by " + server.getIssuerX500Principal().getName() + " " + server.getSigAlgName() + " " + server.getSerialNumber() + " " + server.getNotAfter().getTime());
        server.verify(root.getPublicKey());
        new Try("wrong key") { Object run() throws Exception { root.verify(server.getPublicKey()); return null; } };
        Signature s = Signature.getInstance("SHA256withRSA");
        s.initSign(KeyFactory.getInstance("RSA").generatePrivate(new PKCS8EncodedKeySpec(bytes(KEY)))); s.update(data(9, 9)); byte[] b = s.sign();
        s.initVerify(server); s.update(data(9, 9));
        print("signature of the certificate's key " + s.verify(b));
        PKIXParameters p = new PKIXParameters(Collections.singleton(new TrustAnchor(root, null)));
        p.setRevocationEnabled(false); p.setDate(new Date(1893456000000L));
        PKIXCertPathValidatorResult r = (PKIXCertPathValidatorResult)CertPathValidator.getInstance("PKIX").validate(f.generateCertPath(Collections.singletonList(server)), p);
        print("path " + r.getPublicKey().getAlgorithm() + " " + r.getTrustAnchor().getTrustedCert().equals(root));
        KeyStore k = make("JKS");
        print("anchors " + new PKIXParameters(k).getTrustAnchors().size());
    }

    // --- files for the other Java ---

    static void files(boolean write, File dir) throws Exception {
        String[] types = { "JKS", "JCEKS", "PKCS12" };
        for(int i = 0; i < 3; i++) {
            File f = new File(dir, "test." + types[i].toLowerCase());
            if(write) { OutputStream o = new FileOutputStream(f); make(types[i]).store(o, "geheim".toCharArray()); o.close(); }
            else { KeyStore s = KeyStore.getInstance(types[i]); InputStream in = new FileInputStream(f); s.load(in, "geheim".toCharArray()); in.close(); show("file", s, "geheim"); }
        }
    }

    static long start;
    static void took(String what, int bytes) {
        long t = Math.max(1, System.currentTimeMillis() - start);
        System.out.println(what + " " + t + " ms" + (bytes > 0 ? ", " + bytes / t + " KB/s" : ""));
        start = System.currentTimeMillis();
    }

    static void time() throws Exception {
        byte[] d = data(50000, 1);
        start = System.currentTimeMillis();
        String[] h = { "MD5", "SHA-1", "SHA-256", "SHA-512" };
        MessageDigest.getInstance("MD5"); took("first use", 0);
        for(int i = 0; i < h.length; i++) { MessageDigest.getInstance(h[i]).digest(d); took(h[i], d.length); }
        String[] c = { "AES", "DES", "DESede", "Blowfish", "RC2", "RC4" };
        for(int i = 0; i < c.length; i++) {
            Cipher x = Cipher.getInstance(i == 5 ? c[i] : c[i] + "/CBC/PKCS5Padding");
            Key k = KeyGenerator.getInstance(c[i]).generateKey(); x.init(1, k); took(c[i] + " key", 0); x.doFinal(d); took(c[i], d.length);
        }
        PrivateKey k = KeyFactory.getInstance("RSA").generatePrivate(new PKCS8EncodedKeySpec(bytes(KEY)));
        Signature s = Signature.getInstance("SHA1withRSA"); s.initSign(k); took("RSA key", 0); byte[] b = s.sign(); took("RSA 1024 sign", 0);
        s.initVerify(CertificateFactory.getInstance("X.509").generateCertificate(new ByteArrayInputStream(bytes(SERVER)))); took("certificate", 0); s.verify(b); took("RSA 1024 verify", 0);
        KeyPairGenerator g = KeyPairGenerator.getInstance("RSA");
        g.initialize(512); g.generateKeyPair(); took("RSA 512 new pair", 0); g.initialize(1024); g.generateKeyPair(); took("RSA 1024 new pair", 0);
        KeyStore ks = make("PKCS12"); took("PKCS12 new", 0); ByteArrayOutputStream o = new ByteArrayOutputStream(); ks.store(o, "geheim".toCharArray()); took("PKCS12 store", 0); load("PKCS12", o.toByteArray(), "geheim"); took("PKCS12 load", 0);
        load("PKCS12", bytes(NEW), "geheim"); took("PKCS12 AES-256", 0);
    }

    public static void main(String[] args) throws Exception {
        String what = args.length > 0 ? args[0] : "all";
        if(what.equals("write") || what.equals("read")) files(what.equals("write"), new File(args[1]));
        else if(what.equals("time")) { time(); return; }
        else {
            boolean compare = what.equals("compare"), all = compare || what.equals("all");
            if(compare) {
                InputStream in = CryptoTest.class.getResourceAsStream("CryptoTest.txt");
                if(in == null) { print("no CryptoTest.txt to compare with"); return; }
                expected = new BufferedReader(new InputStreamReader(in, "ISO-8859-1"));
            }
            if(all || what.equals("digest")) digest();
            if(all || what.equals("mac")) mac();
            if(all || what.equals("cipher")) cipher();
            if(all || what.equals("stream")) stream();
            if(all || what.equals("password")) password();
            if(all || what.equals("rsa")) rsa();
            if(all || what.equals("dsa")) dsa();
            if(all || what.equals("dh")) dh();
            if(all || what.equals("random")) random();
            if(all || what.equals("store")) store();
            if(all || what.equals("certificate")) certificate();
            if(compare) {
                print("DONE");
                expected = null;
                show("new openssl", load("PKCS12", bytes(NEW), "geheim"), "geheim");
                print(lines + " lines compared with the JDK, " + wrong + " wrong" + (wrong == 0 ? ": ALL OK" : ""));
            }
        }
        print("DONE");
    }
}
