---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-28 09:00:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 65 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 10 |
| Allocations | 37 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 10 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 65-78 cores)</summary>

```
1798466062 65
1798466068 65
1798466073 65
1798466078 65
1798466083 65
1798466088 65
1798466093 65
1798466098 65
1798466103 73
1798466108 73
1798466113 73
1798466118 73
1798466123 73
1798466128 73
1798466133 73
1798466138 76
1798466143 76
1798466148 76
1798466153 76
1798466158 76
```
</details>

---

