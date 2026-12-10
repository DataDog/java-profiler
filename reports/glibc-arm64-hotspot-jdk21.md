---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 10:31:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 36-59 cores)</summary>

```
1796916456 46
1796916461 36
1796916466 36
1796916471 36
1796916476 36
1796916481 36
1796916486 36
1796916491 54
1796916496 54
1796916501 54
1796916506 54
1796916511 54
1796916516 54
1796916521 54
1796916526 54
1796916531 54
1796916536 54
1796916541 59
1796916546 59
1796916551 59
```
</details>

---

