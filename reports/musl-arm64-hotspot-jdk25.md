---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 07:39:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 44-64 cores)</summary>

```
1797338125 44
1797338130 64
1797338135 64
1797338140 64
1797338145 64
1797338150 44
1797338155 44
1797338160 44
1797338165 44
1797338170 44
1797338175 44
1797338180 44
1797338185 44
1797338190 44
1797338195 44
1797338200 44
1797338205 44
1797338210 44
1797338215 44
1797338220 44
```
</details>

---

