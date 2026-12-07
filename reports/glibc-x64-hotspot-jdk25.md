---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 05:47:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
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
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 8 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 88-92 cores)</summary>

```
1796640162 92
1796640167 92
1796640172 88
1796640177 88
1796640182 88
1796640187 88
1796640192 88
1796640197 88
1796640202 88
1796640207 88
1796640212 88
1796640217 88
1796640222 88
1796640227 88
1796640232 88
1796640237 88
1796640242 88
1796640247 88
1796640252 88
1796640257 88
```
</details>

---

