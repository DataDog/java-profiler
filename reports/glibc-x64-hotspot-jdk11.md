---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 05:54:12 EST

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
| CPU Cores (start) | 43 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 36-56 cores)</summary>

```
1796986218 43
1796986223 43
1796986228 43
1796986233 45
1796986238 45
1796986243 45
1796986248 45
1796986253 45
1796986258 45
1796986263 45
1796986268 45
1796986273 45
1796986278 45
1796986283 45
1796986288 45
1796986293 36
1796986298 36
1796986303 56
1796986308 56
1796986313 54
```
</details>

---

