---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 07:39:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 59-63 cores)</summary>

```
1797338145 59
1797338150 59
1797338155 59
1797338160 59
1797338165 59
1797338170 59
1797338175 59
1797338180 59
1797338185 59
1797338190 59
1797338195 59
1797338200 61
1797338205 61
1797338210 61
1797338215 61
1797338220 61
1797338225 61
1797338230 63
1797338235 63
1797338240 63
```
</details>

---

