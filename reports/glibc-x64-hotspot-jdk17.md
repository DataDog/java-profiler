---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-20 13:13:59 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 10 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (2 unique values: 28-30 cores)</summary>

```
1797790185 30
1797790190 30
1797790195 30
1797790200 30
1797790205 30
1797790210 30
1797790215 30
1797790220 30
1797790225 30
1797790230 30
1797790235 30
1797790240 30
1797790245 30
1797790250 30
1797790255 30
1797790260 30
1797790265 30
1797790270 28
1797790275 28
1797790280 28
```
</details>

---

