// magic bitboards for fast sliding piece's moves generation

#pragma once

#include "bitboard.h"

struct Magics {
    ull edgeU, edgeD, edgeL, edgeR;
    ull rookAttack[64], bishopAttack[64];
    ull rookAttackPruned[64], bishopAttackPruned[64]; // without piece and edges
    ull rookPrunedNmb[64], bishopPrunedNmb[64];
    ll rookPrunedIndex[64][20], bishopPrunedIndex[64][20];
    ull rooksMagics[64]={18249043992229773557ull,11284692993210182438ull,13961653339343858701ull,432352158229959584ull,2123388816161006216ull,9942129665354560277ull,3751499951863627004ull,1789455067409694911ull,13711924683225556136ull,15519017767928446941ull,12544321383779213440ull,15535403387100405451ull,18388685898852527684ull,12103310174469171641ull,3751477103760302253ull,14941507840236334797ull,8702159500996808514ull,8373258467733737377ull,8738659832508837506ull,17094381847425527743ull,2556976943112710639ull,14778311676011154832ull,16937984079849944753ull,8462134333624666550ull,8357588237266211375ull,17514109265834900935ull,8707576941353707537ull,15799874206074049128ull,9267851424391251284ull,3040684778842247261ull,7681260550975032539ull,13753736380641754197ull,10448233760291417987ull,16698438125919894209ull,13136655055041901087ull,8778144092756441990ull,1169021749765854489ull,9094633736947887649ull,10236059971190689216ull,15420857155103733656ull,18029052866360333742ull,17087927215663701499ull,12322117083214616371ull,3767074736257186309ull,15916304189344862700ull,559659530470169602ull,3730177656947523246ull,5302833985694796247ull,6027274237610245576ull,10294987194680536932ull,11764157067457470978ull,9780124392388407634ull,1238384763985182228ull,2325399373327102816ull,4263519033397913822ull,7273406555910675595ull,4949706137979520062ull,14243007413172175046ull,6583780191815589894ull,12586428457292644262ull,8360369989941416222ull,17597562836666969326ull,10279259956598934060ull,12406209459029541634ull};
    ull rooksShifts[64]={51,52,52,52,51,51,52,51,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52,52};
    ull bishopsMagics[64]={7694854410496251992ull,9584079615704330732ull,16945971731357090672ull,512786278392451674ull,8375491748662428727ull,6378285625459931641ull,11442998786629176475ull,11671693753658749722ull,8582165055997706414ull,16927841131293805570ull,6330775009183811105ull,4700023174609024687ull,13409096639881273433ull,11208382984842842350ull,13405641899918725185ull,3500344109374887664ull,16878123395709676064ull,10694117669482619175ull,17243345294163150336ull,12352044998402767766ull,13622437195454772276ull,7422038132671664612ull,15194843354667461394ull,9502050436492008967ull,661773420848844994ull,6021860349562428446ull,11406572809980998897ull,15081077979134034467ull,2873437162076823528ull,6008507583467427703ull,6488077644453842318ull,3376813679005210235ull,9555371999537178975ull,18283701536573633296ull,3815250065229428618ull,6366018428622070056ull,12880752318933365968ull,13316752188397949547ull,17209050900077767218ull,17662777816842165071ull,4957564980278745368ull,4414370816871165137ull,13527495992543141458ull,7948517044458158322ull,3488478048853177415ull,6667114061196889705ull,17528197919293090727ull,16880121026623980847ull,5790897619854148726ull,17419445934802493102ull,9225616415182470964ull,3754716409976733175ull,14259108868266481214ull,9529609193096414608ull,10202844381913620597ull,10133774017311955044ull,10875315804387861526ull,15020004238342745095ull,15455164058671667517ull,15726821770628606818ull,4480512931689393773ull,16487533319111191404ull,5414378239120216059ull,598879203052973699ull};
    ull bishopsShifts[64]={55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,54,54,55,55,55,55,55,55,54,54,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55,55};
    Bitboard rookCaptures[64][(1ull << 13)], bishopCaptures[64][(1ull << 10)];
    Bitboard rookCapturesp[64][(1ull << 13)], bishopCapturesp[64][(1ull << 10)];

    void initRook(ll f) {
        unordered_map<ull, ll> mp;
        for (ull msk = 0; msk < (1ull << rookPrunedNmb[f]); msk++) {
            ull walls = 0;
            ll it = 0;
            ull pc = msk;
            ll i = 0;
            while (pc) {
                ll i1 = __builtin_ctzll(pc);
                pc >>= i1;
                pc >>= 1;
                i += i1;
                walls |= (1ull << rookPrunedIndex[f][i]);
                i++;
            }
            // assert(f||walls!=281474976711038ull);
            ull captures = 0;
            for (ll i = f;; i--) {
                captures |= (1ull << i);
                if (!(i & 7) || (walls & (1ull << i)))
                    break;
            }
            for (ll i = f;; i++) {
                captures |= (1ull << i);
                if ((i & 7) == 7 || (walls & (1ull << i)))
                    break;
            }
            for (ll i = f;; i -= 8) {
                captures |= (1ull << i);
                if (!(i >> 3) || (walls & (1ull << i)))
                    break;
            }
            for (ll i = f;; i += 8) {
                captures |= (1ull << i);
                if ((i >> 3) == 7 || (walls & (1ull << i)))
                    break;
            }
            ull key = ((walls * rooksMagics[f]) >> rooksShifts[f]);
            rookCaptures[f][key] = captures;
            rookCapturesp[f][msk] = captures;
        }
    }

    void initBishop(ll f) {
        for (ull msk = 0; msk < (1ull << bishopPrunedNmb[f]); msk++) {
            ull walls = 0;
            ll it = 0;
            ull pc = msk;
            ll i = 0;
            while (pc) {
                ll i1 = __builtin_ctzll(pc);
                pc >>= i1;
                pc >>= 1;
                i += i1;
                walls |= (1ull << bishopPrunedIndex[f][i]);
                i++;
            }
            ull captures = 0;
            for (ll i = f;; i -= 9) {
                captures |= (1ull << i);
                if (!(i & 7) || !(i >> 3) || (walls & (1ull << i)))
                    break;
            }
            for (ll i = f;; i -= 7) {
                captures |= (1ull << i);
                if ((i & 7) == 7 || !(i >> 3) || (walls & (1ull << i)))
                    break;
            }
            for (ll i = f;; i += 9) {
                captures |= (1ull << i);
                if ((i & 7) == 7 || (i >> 3) == 7 || (walls & (1ull << i)))
                    break;
            }
            for (ll i = f;; i += 7) {
                captures |= (1ull << i);
                if (!(i & 7) || (i >> 3) == 7 || (walls & (1ull << i)))
                    break;
            }
            ull key = ((walls * bishopsMagics[f]) >> bishopsShifts[f]);
            bishopCaptures[f][key] = captures;
            bishopCapturesp[f][msk] = captures;
        }
    }

    Magics() {
        for (ll i = 0; i < 64; i++)
            for (ll j = 0; j < (1ll << 14); j++) {
                rookCaptures[i][j] = -1;
                bishopCaptures[i][j] = -1;
            }
        edgeU = ((1ull << 8) - 1);
        edgeD = (edgeU << 56);
        edgeL = 0;
        for (ll i = 0; i < 64; i += 8)
            edgeL |= (1ull << i);
        edgeR = (edgeL << 7);
        for (ll i = 0; i < 8; i++)
            for (ll j = 0; j < 8; j++) {
                ll f = i + j * 8;
                rookAttack[f] = 0;
                bishopAttack[f] = 0;
                rookAttackPruned[f] = 0;
                bishopAttackPruned[f] = 0;
                rookPrunedNmb[f] = 0;
                bishopPrunedNmb[f] = 0;
                for (ll i1 = 0; i1 < 8; i1++)
                    for (ll j1 = 0; j1 < 8; j1++) {
                        ll f2 = i1 + j1 * 8;
                        if (i1 == i || j1 == j)
                            rookAttack[f] |= (1ull << f2);
                        if (abs(i - i1) == abs(j - j1))
                            bishopAttack[f] |= (1ull << f2);
                    }
                rookAttackPruned[f] = rookAttack[f];
                if (i != 0)
                    rookAttackPruned[f] &= (ull(-1) - edgeL);
                if (i != 7)
                    rookAttackPruned[f] &= (ull(-1) - edgeR);
                if (j != 0)
                    rookAttackPruned[f] &= (ull(-1) - edgeU);
                if (j != 7)
                    rookAttackPruned[f] &= (ull(-1) - edgeD);
                rookAttackPruned[f] &= (ull(-1) - (1ull << f));
                ll itt = 0;
                for (ll i1 = 0; i1 < 20; i1++)
                    rookPrunedIndex[f][i1] = -1;
                for (ll i1 = 0; i1 < 64; i1++)
                    if (rookAttackPruned[f] & (1ull << i1)) {
                        rookPrunedNmb[f]++;
                        rookPrunedIndex[f][itt] = i1;
                        itt++;
                    }

                bishopAttackPruned[f] = bishopAttack[f];
                bishopAttackPruned[f] &= (ull(-1) - (edgeU | edgeD | edgeL | edgeR));
                bishopAttackPruned[f] &= (ull(-1) - (1ull << f));
                itt = 0;
                for (ll i1 = 0; i1 < 20; i1++)
                    bishopPrunedIndex[f][i1] = -1;
                for (ll i1 = 0; i1 < 64; i1++)
                    if (bishopAttackPruned[f] & (1ull << i1)) {
                        bishopPrunedNmb[f]++;
                        bishopPrunedIndex[f][itt] = i1;
                        itt++;
                    }
            }
        for (ll i = 0; i < 64; i++) {
            initRook(i);
            initBishop(i);
        }
    }
};

Magics magic;
