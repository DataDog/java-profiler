---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 10:57:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 88 |
| CPU Cores (end) | 89 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 130 |
| Sample Rate | 2.17/sec |
| Health Score | 136% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 88-92 cores)</summary>

```
1796745123 88
1796745128 88
1796745133 88
1796745138 90
1796745143 90
1796745148 90
1796745153 90
1796745158 90
1796745163 90
1796745168 90
1796745173 90
1796745178 90
1796745183 90
1796745188 90
1796745193 90
1796745198 92
1796745203 92
1796745208 89
1796745213 89
1796745218 89
```
</details>

---

