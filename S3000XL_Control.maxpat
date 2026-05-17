{
  "patcher": {
    "fileversion": 1,
    "appversion": {
      "major": 9,
      "minor": 0,
      "revision": 10,
      "architecture": "x64",
      "modernui": 1
    },
    "classnamespace": "box",
    "rect": [
      400.0,
      483.0,
      720.0,
      440.0
    ],
    "gridsize": [
      15.0,
      15.0
    ],
    "boxes": [
      {
        "box": {
          "fontsize": 14.0,
          "id": "obj-6cb647cd",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -1014.0,
            -1050.0,
            440.0,
            23.0
          ],
          "text": "S3000XL Control  \u2014  Akai S3000XL SysEx controller"
        }
      },
      {
        "box": {
          "fontsize": 10.0,
          "id": "obj-7b9f55cb",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -1014.0,
            -1030.0,
            520.0,
            18.0
          ],
          "text": "Verify parameter offsets against your S3000XL Operator's Manual Appendix 6 before trusting."
        }
      },
      {
        "box": {
          "fontsize": 12.0,
          "id": "obj-5df993b1",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -1024.0,
            -1022.0,
            70.0,
            20.0
          ],
          "text": "TARGET"
        }
      },
      {
        "box": {
          "id": "obj-30f2f037",
          "maxclass": "live.menu",
          "numinlets": 1,
          "numoutlets": 3,
          "outlettype": [
            "",
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -944.0,
            -1005.0,
            80.0,
            15.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "Ch 1",
                "Ch 2",
                "Ch 3",
                "Ch 4",
                "Ch 5",
                "Ch 6",
                "Ch 7",
                "Ch 8",
                "Ch 9",
                "Ch 10",
                "Ch 11",
                "Ch 12",
                "Ch 13",
                "Ch 14",
                "Ch 15",
                "Ch 16"
              ],
              "parameter_initial": [
                0.0
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "SysEx Channel",
              "parameter_mmax": 15.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Ch",
              "parameter_type": 2,
              "parameter_unitstyle": 0,
              "parameter_mmin": 0.0
            }
          },
          "varname": "channel"
        }
      },
      {
        "box": {
          "id": "obj-c7eff54e",
          "maxclass": "live.menu",
          "numinlets": 1,
          "numoutlets": 3,
          "outlettype": [
            "",
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -864.0,
            -1005.0,
            80.0,
            15.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "P000",
                "P001",
                "P002",
                "P003",
                "P004",
                "P005",
                "P006",
                "P007",
                "P008",
                "P009",
                "P010",
                "P011",
                "P012",
                "P013",
                "P014",
                "P015",
                "P016",
                "P017",
                "P018",
                "P019",
                "P020",
                "P021",
                "P022",
                "P023",
                "P024",
                "P025",
                "P026",
                "P027",
                "P028",
                "P029",
                "P030",
                "P031",
                "P032",
                "P033",
                "P034",
                "P035",
                "P036",
                "P037",
                "P038",
                "P039",
                "P040",
                "P041",
                "P042",
                "P043",
                "P044",
                "P045",
                "P046",
                "P047",
                "P048",
                "P049",
                "P050",
                "P051",
                "P052",
                "P053",
                "P054",
                "P055",
                "P056",
                "P057",
                "P058",
                "P059",
                "P060",
                "P061",
                "P062",
                "P063",
                "P064",
                "P065",
                "P066",
                "P067",
                "P068",
                "P069",
                "P070",
                "P071",
                "P072",
                "P073",
                "P074",
                "P075",
                "P076",
                "P077",
                "P078",
                "P079",
                "P080",
                "P081",
                "P082",
                "P083",
                "P084",
                "P085",
                "P086",
                "P087",
                "P088",
                "P089",
                "P090",
                "P091",
                "P092",
                "P093",
                "P094",
                "P095",
                "P096",
                "P097",
                "P098",
                "P099",
                "P100",
                "P101",
                "P102",
                "P103",
                "P104",
                "P105",
                "P106",
                "P107",
                "P108",
                "P109",
                "P110",
                "P111",
                "P112",
                "P113",
                "P114",
                "P115",
                "P116",
                "P117",
                "P118",
                "P119",
                "P120",
                "P121",
                "P122",
                "P123",
                "P124",
                "P125",
                "P126",
                "P127"
              ],
              "parameter_initial": [
                0.0
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "Program #",
              "parameter_mmax": 127.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Prog",
              "parameter_type": 2,
              "parameter_unitstyle": 0,
              "parameter_mmin": 0.0
            }
          },
          "varname": "program"
        }
      },
      {
        "box": {
          "id": "obj-6dff0954",
          "maxclass": "live.menu",
          "numinlets": 1,
          "numoutlets": 3,
          "outlettype": [
            "",
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -784.0,
            -1005.0,
            80.0,
            15.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "KG 1",
                "KG 2",
                "KG 3",
                "KG 4",
                "KG 5",
                "KG 6",
                "KG 7",
                "KG 8",
                "KG 9",
                "KG 10",
                "KG 11",
                "KG 12",
                "KG 13",
                "KG 14",
                "KG 15",
                "KG 16",
                "KG 17",
                "KG 18",
                "KG 19",
                "KG 20",
                "KG 21",
                "KG 22",
                "KG 23",
                "KG 24",
                "KG 25",
                "KG 26",
                "KG 27",
                "KG 28",
                "KG 29",
                "KG 30",
                "KG 31",
                "KG 32",
                "KG 33",
                "KG 34",
                "KG 35",
                "KG 36",
                "KG 37",
                "KG 38",
                "KG 39",
                "KG 40",
                "KG 41",
                "KG 42",
                "KG 43",
                "KG 44",
                "KG 45",
                "KG 46",
                "KG 47",
                "KG 48",
                "KG 49",
                "KG 50",
                "KG 51",
                "KG 52",
                "KG 53",
                "KG 54",
                "KG 55",
                "KG 56",
                "KG 57",
                "KG 58",
                "KG 59",
                "KG 60",
                "KG 61",
                "KG 62",
                "KG 63",
                "KG 64",
                "KG 65",
                "KG 66",
                "KG 67",
                "KG 68",
                "KG 69",
                "KG 70",
                "KG 71",
                "KG 72",
                "KG 73",
                "KG 74",
                "KG 75",
                "KG 76",
                "KG 77",
                "KG 78",
                "KG 79",
                "KG 80",
                "KG 81",
                "KG 82",
                "KG 83",
                "KG 84",
                "KG 85",
                "KG 86",
                "KG 87",
                "KG 88",
                "KG 89",
                "KG 90",
                "KG 91",
                "KG 92",
                "KG 93",
                "KG 94",
                "KG 95",
                "KG 96",
                "KG 97",
                "KG 98",
                "KG 99"
              ],
              "parameter_initial": [
                0.0
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "Keygroup #",
              "parameter_mmax": 98.0,
              "parameter_modmode": 0,
              "parameter_shortname": "KG",
              "parameter_type": 2,
              "parameter_unitstyle": 0,
              "parameter_mmin": 0.0
            }
          },
          "varname": "keygroup"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-ee2e51a4",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -944.0,
            -1022.0,
            70.0,
            17.0
          ],
          "text": "CHANNEL",
          "textcolor": [
            0.85,
            0.85,
            0.85,
            1.0
          ]
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-a99663c7",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -864.0,
            -1022.0,
            70.0,
            17.0
          ],
          "text": "PROGRAM",
          "textcolor": [
            0.85,
            0.85,
            0.85,
            1.0
          ]
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-14d81227",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -784.0,
            -1022.0,
            70.0,
            17.0
          ],
          "text": "KEYGROUP",
          "textcolor": [
            0.85,
            0.85,
            0.85,
            1.0
          ]
        }
      },
      {
        "box": {
          "id": "obj-3e11da31",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -944.0,
            -965.0,
            120.0,
            22.0
          ],
          "text": "prepend channel"
        }
      },
      {
        "box": {
          "id": "obj-6c120c96",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -889.0,
            -965.0,
            120.0,
            22.0
          ],
          "text": "prepend program"
        }
      },
      {
        "box": {
          "id": "obj-d8ac302d",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -834.0,
            -965.0,
            120.0,
            22.0
          ],
          "text": "prepend keygroup"
        }
      },
      {
        "box": {
          "fontsize": 11.0,
          "id": "obj-e0c4f225",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -1014.0,
            -925.0,
            120.0,
            19.0
          ],
          "text": "FILTER"
        }
      },
      {
        "box": {
          "id": "obj-5dec9434",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -1014.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Cutoff",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Cutoff",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "cutoff"
        }
      },
      {
        "box": {
          "id": "obj-f5e63083",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -1014.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend cutoff"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-52943149",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -1014.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "Cut"
        }
      },
      {
        "box": {
          "id": "obj-db37382a",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -969.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Resonance",
              "parameter_mmax": 15.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Resonance",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "resonance"
        }
      },
      {
        "box": {
          "id": "obj-0be6887e",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -969.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend resonance"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-3f7a1ae5",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -969.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "Reso"
        }
      },
      {
        "box": {
          "fontsize": 11.0,
          "id": "obj-6c80cf1c",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -694.0,
            -925.0,
            120.0,
            19.0
          ],
          "text": "FLT ENV"
        }
      },
      {
        "box": {
          "id": "obj-94f8d1fe",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -694.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Flt Depth",
              "parameter_mmax": 50.0,
              "parameter_mmin": -50.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Flt Depth",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "flt_depth"
        }
      },
      {
        "box": {
          "id": "obj-29d69800",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -694.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend flt_depth"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-09b85c04",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -694.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "Depth"
        }
      },
      {
        "box": {
          "id": "obj-9f0c5ca1",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -649.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Flt Attack",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Flt Attack",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "flt_attack"
        }
      },
      {
        "box": {
          "id": "obj-cd4acda5",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -649.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend flt_attack"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-8a1aad92",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -649.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "A"
        }
      },
      {
        "box": {
          "id": "obj-474ac360",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -604.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Flt Decay",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Flt Decay",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "flt_decay"
        }
      },
      {
        "box": {
          "id": "obj-2cb35e88",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -604.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend flt_decay"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-9e4a9d79",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -604.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "D"
        }
      },
      {
        "box": {
          "id": "obj-8a856751",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -559.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Flt Sustain",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Flt Sustain",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "flt_sustain"
        }
      },
      {
        "box": {
          "id": "obj-065a44e9",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -559.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend flt_sustain"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-9e4c7aec",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -559.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "S"
        }
      },
      {
        "box": {
          "id": "obj-cedf6e95",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -514.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Flt Release",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Flt Release",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "flt_release"
        }
      },
      {
        "box": {
          "id": "obj-3d938d60",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -514.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend flt_release"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-7b539df0",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -514.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "R"
        }
      },
      {
        "box": {
          "fontsize": 11.0,
          "id": "obj-2227aa8b",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -904.0,
            -925.0,
            120.0,
            19.0
          ],
          "text": "AMP ENV"
        }
      },
      {
        "box": {
          "id": "obj-2e3bc2f5",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -904.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Amp Attack",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Amp Attack",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "amp_attack"
        }
      },
      {
        "box": {
          "id": "obj-18a1e91b",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -904.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend amp_attack"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-93f8fadc",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -904.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "A"
        }
      },
      {
        "box": {
          "id": "obj-bceb97f0",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -859.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Amp Decay",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Amp Decay",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "amp_decay"
        }
      },
      {
        "box": {
          "id": "obj-884e42fa",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -859.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend amp_decay"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-973d1574",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -859.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "D"
        }
      },
      {
        "box": {
          "id": "obj-838ce048",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -814.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Amp Sustain",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Amp Sustain",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "amp_sustain"
        }
      },
      {
        "box": {
          "id": "obj-55e4f33f",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -814.0,
            -830.0,
            124.0,
            22.0
          ],
          "text": "prepend amp_sustain"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-b83fb5a7",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -814.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "S"
        }
      },
      {
        "box": {
          "id": "obj-3b7b1219",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -769.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Amp Release",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Amp Release",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "amp_release"
        }
      },
      {
        "box": {
          "id": "obj-7f5fbb5e",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -769.0,
            -830.0,
            125.0,
            22.0
          ],
          "text": "prepend amp_release"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-f862c1a0",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -769.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "R"
        }
      },
      {
        "box": {
          "fontsize": 11.0,
          "id": "obj-9c92ffbd",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -454.0,
            -925.0,
            120.0,
            19.0
          ],
          "text": "LFO"
        }
      },
      {
        "box": {
          "id": "obj-e9cc92d7",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -454.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Lfo Rate",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Lfo Rate",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "lfo_rate"
        }
      },
      {
        "box": {
          "id": "obj-4a53b7d9",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -454.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend lfo_rate"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-77125a0e",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -454.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "Rate"
        }
      },
      {
        "box": {
          "id": "obj-a9949ab1",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            -409.0,
            -905.0,
            40.0,
            48.0
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "Lfo Depth",
              "parameter_mmax": 99.0,
              "parameter_modmode": 0,
              "parameter_shortname": "Lfo Depth",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "lfo_depth"
        }
      },
      {
        "box": {
          "id": "obj-4f2a85fa",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -409.0,
            -830.0,
            120.0,
            22.0
          ],
          "text": "prepend lfo_depth"
        }
      },
      {
        "box": {
          "fontsize": 9.0,
          "id": "obj-e1aeb704",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -409.0,
            -850.0,
            44.0,
            17.0
          ],
          "text": "Depth"
        }
      },
      {
        "box": {
          "id": "obj-bc8bb619",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ],
          "patching_rect": [
            -694.0,
            -790.0,
            100.0,
            22.0
          ],
          "saved_object_attributes": {
            "filename": "sysex.js",
            "parameter_enable": 0
          },
          "text": "js sysex.js"
        }
      },
      {
        "box": {
          "id": "obj-6cdbb18c",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -694.0,
            -750.0,
            60.0,
            22.0
          ],
          "text": "midiout"
        }
      },
      {
        "box": {
          "id": "obj-b5f722e8",
          "maxclass": "message",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -1014.0,
            -710.0,
            680.0,
            22.0
          ],
          "text": "(no sysex sent yet)"
        }
      },
      {
        "box": {
          "fontsize": 10.0,
          "id": "obj-8370a5cd",
          "maxclass": "comment",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            -1014.0,
            -730.0,
            200.0,
            18.0
          ],
          "text": "Last SysEx bytes:"
        }
      },
      {
        "box": {
          "id": "obj-midiin-passthru",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 1,
          "outlettype": [
            "int"
          ],
          "patching_rect": [
            -774.0,
            -750.0,
            60.0,
            22.0
          ],
          "text": "midiin"
        }
      },
      {
        "box": {
          "id": "obj-tic-0",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -1044.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-0",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -1044.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-1",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -999.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-1",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -999.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-2",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -724.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-2",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -724.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-3",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -679.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-3",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -679.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-4",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -634.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-4",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -634.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-5",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -589.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-5",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -589.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-6",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -544.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-6",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -544.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-7",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -934.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-7",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -934.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-8",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -889.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-8",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -889.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-9",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -844.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-9",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -844.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-10",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -799.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-10",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -799.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-11",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -484.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-11",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -484.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      },
      {
        "box": {
          "id": "obj-tic-12",
          "maxclass": "newobj",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "int",
            "clear"
          ],
          "patching_rect": [
            -439.0,
            -852.0,
            60.0,
            22.0
          ],
          "text": "t i clear"
        }
      },
      {
        "box": {
          "id": "obj-pipe-12",
          "maxclass": "newobj",
          "numinlets": 2,
          "numoutlets": 1,
          "outlettype": [
            ""
          ],
          "patching_rect": [
            -439.0,
            -827.0,
            70.0,
            22.0
          ],
          "text": "pipe 150"
        }
      }
    ],
    "lines": [
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-065a44e9",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-0be6887e",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-18a1e91b",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-29d69800",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-2cb35e88",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-7",
            0
          ],
          "source": [
            "obj-2e3bc2f5",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-3e11da31",
            0
          ],
          "source": [
            "obj-30f2f037",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-10",
            0
          ],
          "source": [
            "obj-3b7b1219",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-3d938d60",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-3e11da31",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-4",
            0
          ],
          "source": [
            "obj-474ac360",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-4a53b7d9",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-4f2a85fa",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-55e4f33f",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-0",
            0
          ],
          "source": [
            "obj-5dec9434",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-6c120c96",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-d8ac302d",
            0
          ],
          "source": [
            "obj-6dff0954",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-7f5fbb5e",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-9",
            0
          ],
          "source": [
            "obj-838ce048",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-884e42fa",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-5",
            0
          ],
          "source": [
            "obj-8a856751",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-2",
            0
          ],
          "source": [
            "obj-94f8d1fe",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-3",
            0
          ],
          "source": [
            "obj-9f0c5ca1",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-12",
            0
          ],
          "source": [
            "obj-a9949ab1",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-6cdbb18c",
            0
          ],
          "source": [
            "obj-bc8bb619",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-b5f722e8",
            0
          ],
          "source": [
            "obj-bc8bb619",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-8",
            0
          ],
          "source": [
            "obj-bceb97f0",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-6c120c96",
            0
          ],
          "source": [
            "obj-c7eff54e",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-cd4acda5",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-6",
            0
          ],
          "source": [
            "obj-cedf6e95",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-d8ac302d",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-1",
            0
          ],
          "source": [
            "obj-db37382a",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-tic-11",
            0
          ],
          "source": [
            "obj-e9cc92d7",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-bc8bb619",
            0
          ],
          "source": [
            "obj-f5e63083",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-6cdbb18c",
            0
          ],
          "source": [
            "obj-midiin-passthru",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-f5e63083",
            0
          ],
          "source": [
            "obj-pipe-0",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-0be6887e",
            0
          ],
          "source": [
            "obj-pipe-1",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-7f5fbb5e",
            0
          ],
          "source": [
            "obj-pipe-10",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-4a53b7d9",
            0
          ],
          "source": [
            "obj-pipe-11",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-4f2a85fa",
            0
          ],
          "source": [
            "obj-pipe-12",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-29d69800",
            0
          ],
          "source": [
            "obj-pipe-2",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-cd4acda5",
            0
          ],
          "source": [
            "obj-pipe-3",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-2cb35e88",
            0
          ],
          "source": [
            "obj-pipe-4",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-065a44e9",
            0
          ],
          "source": [
            "obj-pipe-5",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-3d938d60",
            0
          ],
          "source": [
            "obj-pipe-6",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-18a1e91b",
            0
          ],
          "source": [
            "obj-pipe-7",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-884e42fa",
            0
          ],
          "source": [
            "obj-pipe-8",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-55e4f33f",
            0
          ],
          "source": [
            "obj-pipe-9",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-0",
            1
          ],
          "source": [
            "obj-tic-0",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-0",
            0
          ],
          "source": [
            "obj-tic-0",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-1",
            1
          ],
          "source": [
            "obj-tic-1",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-1",
            0
          ],
          "source": [
            "obj-tic-1",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-10",
            1
          ],
          "source": [
            "obj-tic-10",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-10",
            0
          ],
          "source": [
            "obj-tic-10",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-11",
            1
          ],
          "source": [
            "obj-tic-11",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-11",
            0
          ],
          "source": [
            "obj-tic-11",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-12",
            1
          ],
          "source": [
            "obj-tic-12",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-12",
            0
          ],
          "source": [
            "obj-tic-12",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-2",
            1
          ],
          "source": [
            "obj-tic-2",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-2",
            0
          ],
          "source": [
            "obj-tic-2",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-3",
            1
          ],
          "source": [
            "obj-tic-3",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-3",
            0
          ],
          "source": [
            "obj-tic-3",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-4",
            1
          ],
          "source": [
            "obj-tic-4",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-4",
            0
          ],
          "source": [
            "obj-tic-4",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-5",
            1
          ],
          "source": [
            "obj-tic-5",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-5",
            0
          ],
          "source": [
            "obj-tic-5",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-6",
            1
          ],
          "source": [
            "obj-tic-6",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-6",
            0
          ],
          "source": [
            "obj-tic-6",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-7",
            1
          ],
          "source": [
            "obj-tic-7",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-7",
            0
          ],
          "source": [
            "obj-tic-7",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-8",
            1
          ],
          "source": [
            "obj-tic-8",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-8",
            0
          ],
          "source": [
            "obj-tic-8",
            0
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-9",
            1
          ],
          "source": [
            "obj-tic-9",
            1
          ]
        }
      },
      {
        "patchline": {
          "destination": [
            "obj-pipe-9",
            0
          ],
          "source": [
            "obj-tic-9",
            0
          ]
        }
      }
    ],
    "parameters": {
      "obj-2e3bc2f5": [
        "Amp Attack",
        "Amp Attack",
        0
      ],
      "obj-30f2f037": [
        "SysEx Channel",
        "Ch",
        0
      ],
      "obj-3b7b1219": [
        "Amp Release",
        "Amp Release",
        0
      ],
      "obj-474ac360": [
        "Flt Decay",
        "Flt Decay",
        0
      ],
      "obj-5dec9434": [
        "Cutoff",
        "Cutoff",
        0
      ],
      "obj-6dff0954": [
        "Keygroup #",
        "KG",
        0
      ],
      "obj-838ce048": [
        "Amp Sustain",
        "Amp Sustain",
        0
      ],
      "obj-8a856751": [
        "Flt Sustain",
        "Flt Sustain",
        0
      ],
      "obj-94f8d1fe": [
        "Flt Depth",
        "Flt Depth",
        0
      ],
      "obj-9f0c5ca1": [
        "Flt Attack",
        "Flt Attack",
        0
      ],
      "obj-a9949ab1": [
        "Lfo Depth",
        "Lfo Depth",
        0
      ],
      "obj-bceb97f0": [
        "Amp Decay",
        "Amp Decay",
        0
      ],
      "obj-c7eff54e": [
        "Program #",
        "Prog",
        0
      ],
      "obj-cedf6e95": [
        "Flt Release",
        "Flt Release",
        0
      ],
      "obj-db37382a": [
        "Resonance",
        "Resonance",
        0
      ],
      "obj-e9cc92d7": [
        "Lfo Rate",
        "Lfo Rate",
        0
      ],
      "parameterbanks": {
        "0": {
          "index": 0,
          "name": "",
          "parameters": [
            "-",
            "-",
            "-",
            "-",
            "-",
            "-",
            "-",
            "-"
          ],
          "buttons": [
            "-",
            "-",
            "-",
            "-",
            "-",
            "-",
            "-",
            "-"
          ]
        }
      },
      "inherited_shortname": 1
    },
    "dependency_cache": [
      {
        "name": "sysex.js",
        "bootpath": "~/Documents/akai midi control",
        "patcherrelativepath": ".",
        "type": "TEXT",
        "implicit": 1
      }
    ],
    "autosave": 0,
    "oscreceiveudpport": 0
  }
}