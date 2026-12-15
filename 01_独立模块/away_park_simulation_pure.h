#pragma once
#include <cstdint>
static constexpr uint8_t AWAY_PARK_SIM_SEATBELT_PURE=1u, AWAY_PARK_SIM_SEAT_PURE=2u;
static constexpr uint32_t AWAY_PARK_SIM_TEMPLATE_FRESH_MS_PURE=500u, AWAY_PARK_SIM_RESEND_MS_PURE=2u, AWAY_PARK_SIM_3C2_RESEND_MS_PURE=2u;
static inline uint8_t awayParkSimulationChecksum30aPure(const uint8_t*d){uint16_t s=0x0D;for(uint8_t i=0;i<7;i++)s+=d[i];return (uint8_t)s;}
static inline uint8_t awayParkSimulationChecksum30a4Pure(const uint8_t*d){uint16_t s=0x0D;for(uint8_t i=0;i<3;i++)s+=d[i];return (uint8_t)s;}
static inline uint8_t awayParkSimulationChecksum3a1Pure(const uint8_t*d){uint16_t s=0xC0;for(uint8_t i=0;i<7;i++)s+=d[i];return (uint8_t)s;}
static inline bool awayParkSimulationApply30aPure(uint8_t*d,uint8_t n,uint8_t m,bool adv){if(!d)return false;if(n==4){if(awayParkSimulationChecksum30a4Pure(d)!=d[3])return false;if(m&2)d[0]=(d[0]&0xF8)|1;if(m&1)d[0]=(d[0]&0xE7)|8;if(adv)d[2]=(d[2]&0x0F)|((((d[2]>>4)+1)&15)<<4);d[3]=awayParkSimulationChecksum30a4Pure(d);return true;}if(n!=8||awayParkSimulationChecksum30aPure(d)!=d[7])return false;if(m&2)d[0]=(d[0]&0xF8)|1;if(m&1)d[0]=(d[0]&0xE7)|8;if(adv)d[6]=(d[6]&0x0F)|((((d[6]>>4)+1)&15)<<4);d[7]=awayParkSimulationChecksum30aPure(d);return true;}
static inline bool awayParkSimulationApply3a1Pure(uint8_t*d,uint8_t n,uint8_t m,bool adv){if(!d||n!=8||(d[6]&15)!=2||awayParkSimulationChecksum3a1Pure(d)!=d[7])return false;if(m&2)d[0]|=0x80;if(m&1){d[1]&=0xDF;d[3]|=0x40;d[3]&=0xEF;d[4]&=0xFC;}if(m&4)d[3]|=0x80;if(adv)d[6]=(d[6]&0x0F)|((((d[6]>>4)+1)&15)<<4);d[7]=awayParkSimulationChecksum3a1Pure(d);return true;}
// 0x3C2 m0 的原始座椅开关：frontBuckleSwitch=byte6 bit0-1，frontOccupancySwitch=byte6 bit2-3；2=ON，1=OFF。
static inline bool awayParkSimulationApply3c2Pure(uint8_t*d,uint8_t n,uint8_t m){if(!d||n!=8||(d[0]&3u)!=0u||m==0u)return false;uint8_t low=d[6]&0x0F;if(m&2)low=(uint8_t)((low&0x03u)|0x08u);if(m&1)low=(uint8_t)((low&0x0Cu)|0x02u);d[6]=(uint8_t)((d[6]&0xF0u)|low);return true;}
// 0x102 VCLEFT_doorStatus：byte0 bit0-3 = frontLatchStatus，2=CLOSED；byte0 bit4-7 是后门，保持原样。
// 0x2E1 VCFRONT_status m0：byte6 bit1=anyClosureOpen，bit2=anyDoorOpen；清零，其余原样。

