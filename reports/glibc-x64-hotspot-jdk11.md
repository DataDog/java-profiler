---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 05:47:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 92 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 8 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 80-92 cores)</summary>

```
1796640150 92
1796640155 92
1796640160 92
1796640165 92
1796640170 88
1796640175 88
1796640180 90
1796640185 90
1796640190 90
1796640195 90
1796640200 90
1796640205 80
1796640210 80
1796640215 80
1796640220 80
1796640225 80
1796640230 80
1796640235 80
1796640240 80
1796640245 80
```
</details>

---

