---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 16:13:41 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796764108 64
1796764113 64
1796764118 64
1796764123 64
1796764128 59
1796764133 59
1796764138 59
1796764143 59
1796764148 59
1796764153 59
1796764158 59
1796764163 59
1796764168 59
1796764173 59
1796764178 59
1796764183 59
1796764188 59
1796764193 59
1796764198 59
1796764203 59
```
</details>

---

