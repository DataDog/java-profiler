---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 04:24:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 38 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 38-46 cores)</summary>

```
1796980737 46
1796980742 46
1796980747 46
1796980752 46
1796980757 46
1796980762 46
1796980767 46
1796980772 46
1796980777 46
1796980782 46
1796980787 46
1796980792 46
1796980797 46
1796980802 46
1796980807 46
1796980812 38
1796980817 38
1796980822 38
1796980827 38
1796980832 38
```
</details>

---

