---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 05:53:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 12 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 55-59 cores)</summary>

```
1796986156 57
1796986161 59
1796986166 59
1796986171 59
1796986176 59
1796986181 59
1796986186 59
1796986191 57
1796986196 57
1796986201 57
1796986206 55
1796986211 55
1796986216 55
1796986221 55
1796986226 55
1796986231 55
1796986236 55
1796986241 55
1796986246 55
1796986251 55
```
</details>

---

