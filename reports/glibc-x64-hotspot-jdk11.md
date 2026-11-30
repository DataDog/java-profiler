---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-11-30 11:51:36 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 50 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 149 |
| Sample Rate | 2.48/sec |
| Health Score | 155% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (1 unique values: 50-50 cores)</summary>

```
1796057197 50
1796057202 50
1796057207 50
1796057212 50
1796057217 50
1796057222 50
1796057227 50
1796057232 50
1796057237 50
1796057242 50
1796057247 50
1796057253 50
1796057258 50
1796057263 50
1796057268 50
1796057273 50
1796057278 50
1796057283 50
1796057288 50
1796057293 50
```
</details>

---

